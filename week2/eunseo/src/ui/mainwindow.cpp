#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "ui_entryeditor.h"
#include <QFile>
#include <QScrollBar>
#include <QTimer>
#include <algorithm>
#include <QSettings> //데이터 저장 및 불러오기
#include <QCheckBox>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace {
const QStringList statuses{"진행 중", "완료"};
const QLocale korean(QLocale::Korean);
// 실행 환경에 따른 데이터 저장 방식 설정
#ifdef Q_OS_WASM //웹 환경 빌드 경우엔 브라우저 저장소
constexpr auto storageFormat = QSettings::WebLocalStorageFormat;
#else //웹 이외의 환경은 OS 기본 저장
constexpr auto storageFormat = QSettings::NativeFormat;
#endif

QIcon entryIcon(bool task)
{
    QPixmap dot(24, 24);
    dot.setDevicePixelRatio(2);
    dot.fill(Qt::transparent);
    QPainter painter(&dot);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(entryColor(task));
    painter.drawEllipse(QRectF(1, 1, 10, 10));
    painter.end();
    return QIcon(dot);
}

QPixmap calendarIcon(int size, bool dark)
{
    QPixmap image(size * 2, size * 2);
    image.setDevicePixelRatio(2);
    image.fill(Qt::transparent);
    QPainter p(&image);
    p.setRenderHint(QPainter::Antialiasing);
    p.scale(size / 40.0, size / 40.0);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(dark ? "#272a30" : "#eff1f4"));
    p.drawRoundedRect(0, 0, 40, 40, 10, 10);
    p.setPen(QPen(QColor(dark ? "#ffffff" : "#737b86"), 1.8, Qt::SolidLine, Qt::RoundCap));
    p.drawRoundedRect(9, 11, 22, 20, 3, 3);
    p.drawLine(9, 17, 31, 17);
    p.drawLine(15, 8, 15, 13);
    p.drawLine(25, 8, 25, 13);
    p.drawPolyline(QPolygon({{15, 24}, {18, 27}, {25, 21}}));
    return image;
}
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setMinimumSize(900, 600);
    QFile style(":/src/ui/planner.qss");
    if (style.open(QFile::ReadOnly))
        setStyleSheet(QString::fromUtf8(style.readAll()));
    ui->brandIcon->setPixmap(calendarIcon(38, true));
    ui->searchLineEdit->setAccessibleName("제목 검색");
    ui->scheduleScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    ui->rowsLayout->setAlignment(Qt::AlignTop);
    ui->calendarWidget->setFocus();
    auto *cal = ui->calendarWidget;
    QTextCharFormat weekday;
    weekday.setForeground(QColor("#69717c"));
    weekday.setBackground(Qt::white);
    cal->setHeaderTextFormat(weekday);
    for (auto day : {Qt::Saturday, Qt::Sunday})
        cal->setWeekdayTextFormat(day, weekday);
    auto updateMonth = [this](int year, int month) {
        ui->monthLabel->setText(QString("%1년 %2월").arg(year).arg(month));
    };
    updateMonth(cal->yearShown(), cal->monthShown());
    connect(cal, &QCalendarWidget::currentPageChanged, this, [this, updateMonth](int year, int month) {
        updateMonth(year, month);
        updateCounts();
    });
    connect(ui->previousButton, &QPushButton::clicked, cal, &QCalendarWidget::showPreviousMonth);
    connect(ui->nextButton, &QPushButton::clicked, cal, &QCalendarWidget::showNextMonth);
    connect(ui->todayButton, &QPushButton::clicked, this, [this]{ showDate(QDate::currentDate()); });
    connect(cal, &QCalendarWidget::selectionChanged, this, [this]{ showDate(ui->calendarWidget->selectedDate()); });
    connect(cal, &QCalendarWidget::clicked, this, [this](QDate date){
        if (!query.isEmpty() || ui->progressButton->isChecked()) showDate(date);
    });
    connect(ui->progressButton, &QPushButton::clicked, this, [this](bool active){
        if (!active) {
            showDate(ui->calendarWidget->selectedDate());
            return;
        }
        query.clear();
        ui->searchLineEdit->clear();
        refresh();
    });
    connect(ui->addTaskButton, &QPushButton::clicked, this, [this]{ refresh(-2, true); });
    connect(ui->addEventButton, &QPushButton::clicked, this, [this]{ refresh(-2, false); });
    auto search = [this]{
        ui->progressButton->setChecked(false);
        query = ui->searchLineEdit->text().trimmed();
        refresh();
    };
    connect(ui->searchButton, &QPushButton::clicked, this, search);
    connect(ui->searchLineEdit, &QLineEdit::returnPressed, this, search);
    connect(ui->resetButton, &QPushButton::clicked, this, [this]{ showDate(ui->calendarWidget->selectedDate()); });
    connect(ui->searchLineEdit, &QLineEdit::textEdited, this, [this](const QString &text){
        if (text.isEmpty() && !query.isEmpty()) { query.clear(); refresh(); }
    });

    connect(ui->subjectFilter, &QComboBox::activated, this, [this]{ refresh(); });
    deadlineClock = new QTimer(this);
    deadlineClock->setSingleShot(true);
    deadlineClock->setTimerType(Qt::PreciseTimer);
    connect(deadlineClock, &QTimer::timeout, this, &MainWindow::updateDeadlines);
    auto prepareStrip = [this](QHBoxLayout *layout, QHBoxLayout *items, QPushButton *more, bool late) {
        layout->setStretch(1, 1);
        connect(more, &QPushButton::clicked, this, [this, late]{
            if (late) ++overduePage;
            else ++deadlinePage;
            updateDeadlines();
        });
        for (int i = 0; i < 3; ++i) {
            auto *button = new QPushButton;
            button->setObjectName(late ? "overdueButton" : "deadlineButton");
            button->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
            button->setCursor(Qt::PointingHandCursor);
            items->addWidget(button);
            connect(button, &QPushButton::clicked, this, [this, button]{
                const int index = button->property("entryIndex").toInt();
                ui->subjectFilter->setCurrentIndex(0);
                showDate(entries.at(index).end.date(), index);
            });
        }
    };
    prepareStrip(ui->deadlineLayout, ui->deadlineItems, ui->moreDeadlines, false);
    prepareStrip(ui->overdueLayout, ui->overdueItems, ui->moreOverdue, true);
    loadData(); // 저장된 데이터 불러오기
    refresh();
}

MainWindow::~MainWindow() { delete ui; }

void MainWindow::showDate(QDate date, int editing)
{
    ui->progressButton->setChecked(false);
    query.clear();
    ui->searchLineEdit->clear();
    QSignalBlocker block(ui->calendarWidget);
    ui->calendarWidget->setSelectedDate(date);
    ui->calendarWidget->showSelectedDate();
    ui->monthLabel->setText(date.toString("yyyy년 M월"));
    refresh(editing);
}

namespace {
QString remainingText(QDateTime now, QDateTime due)
{
    const qint64 ms = now.msecsTo(due);
    if (ms <= 0) {
        const auto minutes = -ms / 60000;
        if (minutes == 0) return "방금 지남";
        if (minutes < 60) return QString("%1분 지남").arg(minutes);
        if (minutes < 1440) return QString("%1시간 지남").arg(minutes / 60);
        return QString("%1일 지남").arg(minutes / 1440);
    }
    const int days = now.date().daysTo(due.date());
    if (ms > 86400000 && days > 0) return QString("D-%1").arg(days);
    const auto minutes = ms / 60000;
    QString text = days == 0 ? "D-Day · " : "";
    if (minutes == 0) return text + "1분 미만 남음";
    if (minutes >= 60) text += QString("%1시간 ").arg(minutes / 60);
    if (minutes % 60) text += QString("%1분 ").arg(minutes % 60);
    return text + "남음";
}
}

// 타이머 갱신 시 열려 있는 편집 화면은 유지한다.
void MainWindow::updateDeadlines()
{
    const auto now = QDateTime::currentDateTime();
    constexpr qint64 window = 72LL * 60 * 60 * 1000;
    qint64 nextCheck = 60000 - now.time().second() * 1000 - now.time().msec();
    QList<int> due, overdue;
    for (int i = 0; i < entries.size(); ++i) {
        const auto &e = entries.at(i);
        if (!e.inProgress() || !e.end.isValid()) continue;
        const auto ms = now.msecsTo(e.end);
        if (e.overdueAt(now) != e.overdueAt(listTime)) {
            // 마감 시각을 넘겨도 작성 중인 입력란과 체크리스트는 유지한다.
            for (int row = 0; row < ui->rowsLayout->count(); ++row) {
                auto *panel = ui->rowsLayout->itemAt(row)->widget();
                if (panel && panel->property("editingIndex").isValid()) {
                    refresh(panel->property("editingIndex").toInt(), true, panel);
                    return;
                }
            }
            refresh();
            return;
        }
        if (e.overdueAt(now)) overdue.append(i);
        else if (ms > window) nextCheck = qMin(nextCheck, ms - window);
        else {
            nextCheck = qMin(nextCheck, ms);
            due.append(i);
        }
        if (auto *label = countdowns.value(i)) {
            const auto color = ms <= 86400000 ? "#b32c37" : ms <= window ? "#a45200" : "#626b79";
            label->setText(QString("<b style='color:%1'>%2</b>").arg(color, remainingText(now, e.end)));
        }
    }
    deadlineClock->start(int(nextCheck));
    auto render = [&](QList<int> &list, int &page, QFrame *panel, QLabel *label,
                      QHBoxLayout *items, QPushButton *more, const QString &heading) {
        std::stable_sort(list.begin(), list.end(), [this](int a, int b) {
            return entries.at(a).end < entries.at(b).end;
        });
        panel->setVisible(!list.isEmpty());
        const int perPage = items->count();
        const int pages = (list.size() + perPage - 1) / perPage;
        if (page >= pages) page = 0;
        label->setText(QString("%1  %2건").arg(heading).arg(list.size()));
        more->setVisible(pages > 1);
        more->setText(QString("%1 / %2  ›").arg(page + 1).arg(pages));
        for (int i = 0; i < perPage; ++i) {
            auto *button = static_cast<QPushButton *>(items->itemAt(i)->widget());
            const int pos = page * perPage + i;
            button->setVisible(pos < list.size());
            if (pos >= list.size()) continue;
            const int index = list.at(pos);
            const auto &e = entries.at(index);
            QString time = remainingText(now, e.end);
            if (time.startsWith("D-") && !time.startsWith("D-Day"))
                time += e.end.toString("  ·  M/d HH:mm");
            const auto title = button->fontMetrics().elidedText(e.title, Qt::ElideRight, 162);
            button->setProperty("entryIndex", index);
            button->setToolTip(e.title + e.end.toString("\nyyyy년 M월 d일 HH:mm 마감"));
            button->setText(QString(title).replace("&", "&&") + "\n" + time);
        }
    };
    render(overdue, overduePage, ui->overduePanel, ui->overdueLabel, ui->overdueItems, ui->moreOverdue, "기한 초과");
    render(due, deadlinePage, ui->deadlinePanel, ui->deadlineLabel, ui->deadlineItems, ui->moreDeadlines, "마감 임박");
}

void MainWindow::updateSubjects()
{
    auto *filter = ui->subjectFilter;
    const QVariant previous = filter->currentData();
    QStringList subjects;
    for (const auto &e : entries)
        if (e.task && !e.overdueAt(listTime) && !subjects.contains(e.subject)) subjects.append(e.subject);
    subjects.sort();
    filter->clear();
    filter->addItem("전체 과목");
    for (const auto &subject : subjects)
        filter->addItem(subject.isEmpty() ? "과목 미지정" : subject, subject);
    if (previous.isValid()) filter->setCurrentIndex(qMax(0, filter->findData(previous)));
}

// 여러 해에 걸친 일정도 현재 달력의 날짜만 집계한다.
void MainWindow::updateCounts()
{
    auto *cal = ui->calendarWidget;
    const QDate first(cal->yearShown(), cal->monthShown(), 1);
    QMap<QDate, DayCounts> counts;
    for (const auto &e : entries) {
        if (e.overdueAt(listTime)) continue;
        const QDate last = qMin(e.end.date(), first.addDays(41));
        for (QDate d = qMax(e.firstVisibleDate(), first.addDays(-7)); d <= last; d = d.addDays(1)) {
            if (e.task) ++counts[d].tasks;
            else ++counts[d].events;
        }
    }
    cal->setCounts(counts);
}

// editing 값이 -1이면 목록, -2이면 새 항목, 0 이상이면 해당 항목 편집
void MainWindow::refresh(int editing, bool newTask, QWidget *draft)
{
    listTime = QDateTime::currentDateTime();
    if (draft) ui->rowsLayout->removeWidget(draft);
    deadlinePage = overduePage = 0;
    countdowns.clear();
    updateSubjects();
    const bool filtered = ui->subjectFilter->currentIndex() > 0;
    while (auto *item = ui->rowsLayout->takeAt(0)) {
        if (auto *widget = item->widget()) {
            widget->hide();
            widget->deleteLater();
        }
        delete item;
    }
    auto *cal = ui->calendarWidget;
    const QDate date = cal->selectedDate();
    const bool searching = !query.isEmpty();
    const bool progress = ui->progressButton->isChecked();
    ui->dayLabel->setText(progress ? "진행 중인 과제" :
                          searching ? "검색 결과" : korean.toString(date, "M월 d일 dddd"));
    ui->resetButton->setText(progress ? "날짜별 보기" : "검색 닫기");
    ui->resetButton->setVisible(searching || progress);
    ui->addTaskButton->setVisible(!searching && !progress);
    ui->addEventButton->setVisible(!searching && !progress);
    QList<int> visible;
    int tasks = 0;
    int activeCount = 0;
    for (int i = 0; i < entries.size(); ++i) {
        const auto &e = entries.at(i);
        if (e.overdueAt(listTime)) continue;
        if (e.inProgress()) ++activeCount;
        if (filtered && (!e.task || e.subject != ui->subjectFilter->currentData().toString()))
            continue;
        const bool matches = progress ? e.inProgress() :
            searching ? e.title.contains(query, Qt::CaseInsensitive) : e.includes(date);
        if (matches) {
            visible.append(i);
            if (e.task) ++tasks;
        }
    }
    updateCounts();
    ui->progressButton->setText(QString("진행 중인 과제  %1").arg(activeCount));
    ui->summaryLabel->setText(progress ? QString("%1건  ·  마감 빠른 순").arg(tasks) :
        QString("<span style='color:%1'>●</span> 과제 %2건 &nbsp;&nbsp; "
                "<span style='color:%3'>●</span> 일정 %4건")
            .arg(entryColor(true).name()).arg(tasks)
            .arg(entryColor(false).name()).arg(visible.size() - tasks));
    std::stable_sort(visible.begin(), visible.end(), [this](int a, int b){
        return entries.at(a).sortTime() < entries.at(b).sortTime();
    });
    ui->scheduleScroll->verticalScrollBar()->setValue(0);
    // 기한 초과 카드를 클릭하면 목록에 다시 넣지 않고 편집기만 연다.
    if (draft) ui->rowsLayout->addWidget(draft);
    else if (editing == -2) showEditor(-1, newTask);
    else if (editing >= 0 && entries.at(editing).overdueAt(listTime))
        showEditor(editing, true);
    for (int i : visible) {
        showRow(i, editing == i);
        if (!draft && editing == i) showEditor(i, entries.at(i).task);
    }
    updateDeadlines();
    if (visible.isEmpty() && editing == -1) {
        auto *empty = new QWidget;
        auto *layout = new QVBoxLayout(empty);
        layout->setContentsMargins(0, 68, 0, 0);
        layout->setSpacing(12);
        auto *icon = new QLabel;
        icon->setPixmap(calendarIcon(54, false));
        auto *title = new QLabel(filtered ? "이 과목에 해당하는 과제가 없어요" :
                                 progress ? "진행 중인 과제가 없어요" :
                                 searching ? "검색 결과가 없어요" : "등록된 항목이 없어요");
        title->setObjectName("emptyTitle");
        auto *hint = new QLabel(filtered ? "전체 과목을 선택해 보세요." :
                                progress ? "날짜를 선택해 과제를 추가하세요." :
                                searching ? "다른 제목으로 검색해 보세요." : "위 버튼으로 과제나 일정을 추가하세요.");
        hint->setObjectName("detail");
        for (auto *label : {icon, title, hint}) {
            label->setAlignment(Qt::AlignCenter);
            layout->addWidget(label);
        }
        ui->rowsLayout->addWidget(empty);
    }
}

void MainWindow::showRow(int index, bool expanded)
{
    const auto &e = entries.at(index);
    auto *row = new QFrame;
    row->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
    row->setObjectName("row");
    auto *box = new QVBoxLayout(row);
    box->setContentsMargins(0, 6, 0, 10);
    auto *line = new QHBoxLayout;
    auto *title = new QPushButton(QString(e.title).replace("&", "&&"));
    title->setObjectName("entryTitle");
    title->setIcon(entryIcon(e.task));
    title->setIconSize(QSize(12, 12));
    title->setToolTip(e.title);
    title->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    line->addWidget(title, 1);
    connect(title, &QPushButton::clicked, this, [this, index, expanded]{ refresh(expanded ? -1 : index); });
    if (e.task) {
        auto *status = new QComboBox;
        status->setObjectName("rowStatus");
        status->addItems(statuses);
        status->setCurrentIndex(e.completed ? 1 : 0);
        status->setDisabled(expanded);
        connect(status, &QComboBox::activated, this,
                [this, index](int value)
                {
                    entries[index].completed = (value == 1);

                    saveData(); // 진행 상태 변경 시 자동 저장
                    refresh();
                });
        line->addWidget(status);
    }
    box->addLayout(line);
    QString text = e.task ? "과제  ·  " : "일정  ·  ";
    if (e.task) {
        text += e.end.toString("yyyy년 M월 d일 HH:mm") + " 마감";
    } else {
        const bool sameDay = e.start.date() == e.end.date();
        text += e.start.toString(query.isEmpty() && sameDay ? "HH:mm" : "yyyy.MM.dd HH:mm");
        text += " – " + e.end.toString(sameDay ? "HH:mm" : "yyyy.MM.dd HH:mm");
    }
    if (!e.subject.isEmpty()) text += "  ·  " + e.subject;
    auto *detail = new QLabel(text);
    detail->setTextFormat(Qt::PlainText);
    detail->setWordWrap(true);
    detail->setObjectName("detail");
    box->addWidget(detail);
    if (e.inProgress()) {
        auto *countdown = new QLabel;
        countdown->setObjectName("countdown");
        countdowns.insert(index, countdown);
        box->addWidget(countdown);
    }
    if (e.task && !expanded) {
        for (int i = 0; i < e.steps.size(); ++i) {
            const auto &step = e.steps.at(i);
            auto *check = new QCheckBox;
            check->setObjectName("taskStep");
            check->setChecked(step.checked);
            check->setToolTip(step.text);
            check->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
            check->setText(QString(step.text).replace("&", "&&"));
            connect(check, &QCheckBox::toggled, this, [this, index, i](bool checked){
                entries[index].steps[i].checked = checked;
                saveData();
            });
            box->addWidget(check);
        }
    }
    ui->rowsLayout->addWidget(row);
}

void MainWindow::showEditor(int index, bool task)
{
    const bool adding = index < 0;
    auto *panel = new QFrame;
    Ui::EntryEditor form;
    form.setupUi(panel);
    panel->setProperty("editingIndex", adding ? -2 : index);
    panel->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
    form.memoEdit->setFixedHeight(74);
    ui->rowsLayout->addWidget(panel);
    const auto date = ui->calendarWidget->selectedDate();
    Entry entry;
    entry.start = QDateTime(date, task ? QTime(0, 0) : QTime(9, 0));
    entry.end = task ? QDateTime(date, QTime(23, 59)) : entry.start.addSecs(3600);
    if (!adding) entry = entries.at(index);
    else if (task) entry.subject = ui->subjectFilter->currentData().toString();
    form.formTitle->setText(QString(task ? "과제" : "일정") + (adding ? " 추가" : " 수정"));
    form.timeLabel->setText(task ? "시작일  ·  진행 중이면 이 날부터 표시" : "시작 일시");
    form.endLabel->setText(task ? "마감 일시" : "종료 일시");
    if (task) form.startEdit->setDisplayFormat("yyyy-MM-dd");
    form.titleEdit->setText(entry.title);
    form.subjectEdit->setText(entry.subject);
    form.memoEdit->setPlainText(entry.memo);
    form.startEdit->setDateTime(entry.start);
    form.endEdit->setDateTime(entry.end);
    form.statusEdit->addItems(statuses);
    form.statusEdit->setCurrentIndex(entry.completed ? 1 : 0);
    form.statusEdit->setVisible(task);
    form.subjectEdit->setVisible(task);
    form.memoEdit->setVisible(task);
    form.checklistEditor->setVisible(task);
    auto addStep = [this, form](const Step &step) {
        auto *row = new QWidget;
        auto *line = new QHBoxLayout(row);
        line->setContentsMargins(0, 0, 0, 0);
        auto *check = new QCheckBox;
        check->setAccessibleName("세부 항목 완료");
        check->setChecked(step.checked);
        auto *input = new QLineEdit(step.text);
        input->setObjectName("stepText");
        input->setPlaceholderText("세부 항목 입력");
        auto *remove = new QPushButton("×");
        remove->setObjectName("removeStep");
        remove->setAccessibleName("세부 항목 삭제");
        line->addWidget(check);
        line->addWidget(input, 1);
        line->addWidget(remove);
        form.stepsLayout->addWidget(row);
        connect(remove, &QPushButton::clicked, row, [row, form]{
            form.stepsLayout->removeWidget(row);
            row->hide();
            row->deleteLater();
        });
        connect(input, &QLineEdit::returnPressed, form.addStepButton, &QPushButton::click);
        if (step.text.isEmpty()) {
            QTimer::singleShot(0, input, [this, input]{
                input->setFocus();
                ui->scheduleScroll->ensureWidgetVisible(input, 0, 60);
            });
        }
    };
    for (const auto &step : entry.steps) addStep(step);
    connect(form.addStepButton, &QPushButton::clicked, panel, [addStep]{ addStep(Step{}); });
    form.deleteButton->setVisible(!adding);
    form.validation->hide();
    connect(form.cancelButton, &QPushButton::clicked, this, [this]{ refresh(); });
    connect(form.deleteButton, &QPushButton::clicked, this, [this, form, index]{
        if (form.saveButton->isEnabled()) {
            form.validation->setText("이 항목을 삭제할까요?");
            form.validation->show();
            form.saveButton->setDisabled(true);
            form.deleteButton->setText("삭제 확인");
            return;
        }
        entries.removeAt(index);

        saveData(); //삭제 시 자동 저장

        refresh();
    });
    connect(form.saveButton, &QPushButton::clicked, this, [this, form, task, index]{
        Entry e;
        e.task = task;
        e.title = form.titleEdit->text().trimmed();
        e.start = form.startEdit->dateTime();
        e.end = form.endEdit->dateTime();
        if (task) {
            e.start.setTime(QTime(0, 0));
            if (e.start.date() > e.end.date()) {
                form.validation->setText("마감일은 시작일과 같거나 이후여야 해요.");
                form.validation->show();
                return;
            }
        }
        if (e.title.isEmpty() || (!task && e.end <= e.start)) {
            form.validation->setText(e.title.isEmpty() ? "제목을 입력하세요." : "종료 일시를 시작 이후로 지정하세요.");
            form.validation->show();
            return;
        }
        if (task) {
            e.subject = form.subjectEdit->text().trimmed();
            e.memo = form.memoEdit->toPlainText();
            e.completed = (form.statusEdit->currentIndex() == 1);
            for (int i = 0; i < form.stepsLayout->count(); ++i) {
                auto *row = form.stepsLayout->itemAt(i)->widget();
                const auto text = row->findChild<QLineEdit *>()->text().trimmed();
                if (!text.isEmpty())
                    e.steps.append(Step{text, row->findChild<QCheckBox *>()->isChecked()});
            }
        }
        if (!task || e.subject != ui->subjectFilter->currentData().toString())
            ui->subjectFilter->setCurrentIndex(0);
        if (index < 0) entries.append(e);
        else entries[index] = e;

        saveData(); //추가 및 수정 시 자동 저장
        if (ui->progressButton->isChecked()) {
            refresh();
            return;
        }

        const QDate selected = ui->calendarWidget->selectedDate();
        showDate(e.includes(selected) ? selected : e.firstVisibleDate());
    });
    QTimer::singleShot(0, panel, [this, panel, form]{
        ui->scheduleScroll->ensureWidgetVisible(panel, 0, 4);
        form.titleEdit->setFocus();
    });
}

// 과제 및 일정 데이터 저장 함수
void MainWindow::saveData()
{
    // 1. 데이터 저장 공간 설정
    QSettings settings(storageFormat,
                       QSettings::UserScope,
                       "EVISION",
                       "StudyPlanner");

    // 2. 저장할 데이터 배열 생성
    settings.beginWriteArray("entries", entries.size());

    // 3. 모든 과제와 일정을 반복하여 저장
    for (int i = 0; i < entries.size(); ++i)
    {
        settings.setArrayIndex(i);

        const Entry &e = entries.at(i);

        settings.setValue("task", e.task);
        settings.setValue("title", e.title);
        settings.setValue("subject", e.subject);
        settings.setValue("memo", e.memo);
        settings.setValue("start", e.start);
        settings.setValue("end", e.end);
        // 기존 저장 데이터와 동일하게 진행 중은 1, 완료는 2로 유지한다.
        settings.setValue("status", e.completed ? 2 : 1);
        QJsonArray steps;
        for (const auto &step : e.steps)
            steps.append(QJsonObject{{"text", step.text}, {"checked", step.checked}});
        settings.setValue("steps", QJsonDocument(steps).toJson(QJsonDocument::Compact));
    }

    // 4. 배열 저장 종료
    settings.endArray();

    // 5. 저장 내용 반영
    settings.sync();

    // 6. 저장 오류 확인
    if (settings.status() != QSettings::NoError)
    {
        qWarning("Failed to save StudyPlanner data.");
    }
}

// 저장된 과제 및 일정 데이터 불러오기
void MainWindow::loadData()
{
    // 1. 저장된 데이터 공간 연결
    QSettings settings(storageFormat,
                       QSettings::UserScope,
                       "EVISION",
                       "StudyPlanner");

    // 2. 불러온 데이터를 임시로 보관할 리스트
    QList<Entry> loadedEntries;

    // 3. 저장된 데이터 개수 확인
    int size = settings.beginReadArray("entries");

    // 4. 저장된 데이터를 하나씩 불러오기
    for (int i = 0; i < size; ++i)
    {
        settings.setArrayIndex(i);

        Entry e;

        e.task = settings.value("task", true).toBool();
        e.title = settings.value("title").toString();
        e.subject = settings.value("subject").toString();
        e.memo = settings.value("memo").toString();
        e.start = settings.value("start").toDateTime();
        e.end = settings.value("end").toDateTime();
        if (e.task && !e.end.isValid()) e.end = e.start;
        e.completed = settings.value("status", 0).toInt() == 2;
        const auto steps = QJsonDocument::fromJson(settings.value("steps").toByteArray()).array();
        for (const auto &value : steps) {
            const auto step = value.toObject();
            const auto text = step.value("text").toString();
            if (!text.isEmpty()) e.steps.append(Step{text, step.value("checked").toBool()});
        }

        // 불러온 데이터를 리스트에 추가
        loadedEntries.append(e);
    }

    // 5. 배열 읽기 종료
    settings.endArray();

    // 6. 불러오기 오류 확인
    if (settings.status() != QSettings::NoError)
    {
        qWarning("Failed to load StudyPlanner data.");
        return;
    }

    // 7. 불러온 데이터를 실제 리스트에 반영
    entries = loadedEntries;
}
