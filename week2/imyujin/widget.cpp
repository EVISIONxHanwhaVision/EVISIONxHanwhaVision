#include	"widget.h"
#include	"ui_widget.h"
#include	<QHeaderView>
#include	<QTableWidgetItem>
namespace	{
enum	Column	{	ColStatus	=	0,	ColPriority	=	1,	ColTitle	=	2	};
}
Widget::Widget(QWidget	*parent)
    :	QWidget(parent)
    ,	ui(new	Ui::Widget)
{
    ui->setupUi(this);
    setWindowTitle("할 일 관리");

    ui->lineEditTitle->setPlaceholderText("할 일을 입력하세요");
    ui->lineEditSearch->setPlaceholderText("검색어 (할 일	제목)");
    ui->comboPriority->addItems({"높음",	"보통", "낮음"});
    ui->comboPriority->setCurrentIndex(1);

    ui->tableWidget->setColumnCount(3);
    ui->tableWidget->setHorizontalHeaderLabels({"상태",	"우선순위",	"할	일"});
    ui->tableWidget->horizontalHeader()->setSectionResizeMode(ColTitle,	QHeaderView::Stretch);
    ui->tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableWidget->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->tableWidget->verticalHeader()->setVisible(false);

    connect(ui->btnAdd,	&QPushButton::clicked,	this,	&Widget::onAdd);
    connect(ui->btnUpdate,	&QPushButton::clicked,	this,	&Widget::onUpdate);
    connect(ui->btnDelete,	&QPushButton::clicked,	this,	&Widget::onDelete);
    connect(ui->btnSearch,	&QPushButton::clicked,	this,	&Widget::onSearch);
    connect(ui->btnClearSearch,	&QPushButton::clicked,	this,	&Widget::onClearSearch);
    connect(ui->lineEditTitle,	&QLineEdit::returnPressed,	this,	&Widget::onAdd);
    connect(ui->lineEditSearch,	&QLineEdit::returnPressed,	this,	&Widget::onSearch);
    connect(ui->tableWidget,	&QTableWidget::itemSelectionChanged,	this,	&Widget::onSelectionChanged);

    addRow("Qt 설치하기",	"높음",	true);
    addRow("할 일 프로그램 만들기",	"높음",	false);
    addRow("GitHub에 제출하기",	"보통",	false);
    addRow("README 읽기",	"낮음",	true);
    showMessage("샘플 데이터가 들어 있어요. 행을 클릭하면 수정/삭제할 수 있어요.");
}
Widget::~Widget()
{
    delete	ui;
}
void	Widget::setRow(int	row,	const	QString	&title,	const	QString	&priority,	bool	done)
{
    ui->tableWidget->setItem(row,	ColStatus,	new	QTableWidgetItem(done	?	"완료"	:	"진행중"));
    ui->tableWidget->setItem(row,	ColPriority,	new	QTableWidgetItem(priority));
    ui->tableWidget->setItem(row,	ColTitle,	new	QTableWidgetItem(title));
}
void	Widget::addRow(const	QString	&title,	const	QString	&priority,	bool	done)
{
    int	row	=	ui->tableWidget->rowCount();
    ui->tableWidget->insertRow(row);
    setRow(row,	title,	priority,	done);
}
void	Widget::clearInputs()
{
    ui->lineEditTitle->clear();
    ui->comboPriority->setCurrentIndex(1);
    ui->checkDone->setChecked(false);
    ui->lineEditTitle->setFocus();
}
void	Widget::showMessage(const	QString	&text)
{
    ui->labelMessage->setText(text);
}

void	Widget::onAdd()
{
    const	QString	title	=	ui->lineEditTitle->text().trimmed();
    if	(title.isEmpty())	{
        showMessage("할 일을 입력해 주세요.");
        return;
    }
    addRow(title,	ui->comboPriority->currentText(),	ui->checkDone->isChecked());
    showMessage(QString("추가했어요:	%1").arg(title));
    clearInputs();
}

void	Widget::onUpdate()
{
    const	int	row	=	ui->tableWidget->currentRow();
    if	(row	<	0)	{
        showMessage("수정할 행을 표에서 먼저 선택해 주세요.");
        return;
    }
    const	QString	title	=	ui->lineEditTitle->text().trimmed();
    if	(title.isEmpty())	{
        showMessage("할 일을 입력해 주세요.");
        return;
    }
    setRow(row,	title,	ui->comboPriority->currentText(),	ui->checkDone->isChecked());
    showMessage(QString("수정했어요:	%1").arg(title));
}

void	Widget::onDelete()
{
    const	int	row	=	ui->tableWidget->currentRow();
    if	(row	<	0)	{
        showMessage("삭제할 행을 표에서 먼저 선택해 주세요.");
        return;
    }
    const	QString	title	=	ui->tableWidget->item(row,	ColTitle)->text();
    ui->tableWidget->removeRow(row);
    clearInputs();
    showMessage(QString("삭제했어요:	%1").arg(title));
}

void	Widget::onSearch()
{
    const	QString	keyword	=	ui->lineEditSearch->text().trimmed();
    int	found	=	0;
    for	(int	row	=	0;	row	<	ui->tableWidget->rowCount();	++row)	{
        const	bool	match	=	ui->tableWidget->item(row,	ColTitle)->text()
        .contains(keyword,	Qt::CaseInsensitive);
        ui->tableWidget->setRowHidden(row,	!match);
        if	(match)
            ++found;
    }

    ui->tableWidget->clearSelection();
    ui->tableWidget->setCurrentCell(-1,	-1);
    showMessage(keyword.isEmpty()
                    ?	QString("전체	%1건").arg(found)
                    :	QString("'%1'	검색	결과:	%2건").arg(keyword).arg(found));
}
void	Widget::onClearSearch()
{
    ui->lineEditSearch->clear();
    onSearch();
}

void	Widget::onSelectionChanged()
{
    const	int	row	=	ui->tableWidget->currentRow();
    if	(row	<	0	||	!ui->tableWidget->item(row,	ColTitle))
        return;
    ui->lineEditTitle->setText(ui->tableWidget->item(row,	ColTitle)->text());
    ui->comboPriority->setCurrentText(ui->tableWidget->item(row,	ColPriority)->text());
    ui->checkDone->setChecked(ui->tableWidget->item(row,	ColStatus)->text()	==	"완료");
}