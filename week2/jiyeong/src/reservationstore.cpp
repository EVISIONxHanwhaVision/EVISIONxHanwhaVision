#include "reservationstore.h"

#include <QRegularExpression>

#include <algorithm>

namespace {

QString digitsOnly(QString text)
{
    static const QRegularExpression notDigit(QStringLiteral("[^0-9]"));
    return text.remove(notDigit);
}

}

const QList<Space> &ReservationStore::spaces()
{
    static const QList<Space> list = {
        {QStringLiteral("회의실"), 15000, 10},
        {QStringLiteral("스터디룸"), 8000, 6},
        {QStringLiteral("파티룸"), 30000, 20},
        {QStringLiteral("연습실"), 12000, 8},
    };
    return list;
}

const Space *ReservationStore::findSpace(const QString &name)
{
    for (const Space &space : spaces()) {
        if (space.name == name)
            return &space;
    }
    return nullptr;
}

int ReservationStore::fee(const Reservation &r)
{
    const Space *space = findSpace(r.space);
    if (!space || r.endMinute <= r.startMinute)
        return 0;
    return space->pricePerHour * (r.endMinute - r.startMinute) / 60;
}

QString ReservationStore::timeText(int minute)
{
    return QStringLiteral("%1:%2")
        .arg(minute / 60, 2, 10, QLatin1Char('0'))
        .arg(minute % 60, 2, 10, QLatin1Char('0'));
}

QString ReservationStore::validate(const Reservation &r) const
{
    const Space *space = findSpace(r.space);
    if (!space)
        return QStringLiteral("공간을 선택해 주세요.");
    if (r.customer.trimmed().isEmpty())
        return QStringLiteral("예약자 이름을 입력해 주세요.");

    static const QRegularExpression phonePattern(QStringLiteral("^[0-9-]+$"));
    const int digits = digitsOnly(r.phone).size();
    if (!phonePattern.match(r.phone).hasMatch() || digits < 9 || digits > 11)
        return QStringLiteral("연락처를 확인해 주세요. 예) 010-1234-5678");

    if (!r.date.isValid())
        return QStringLiteral("날짜를 확인해 주세요.");
    if (r.startMinute < 0 || r.endMinute > 24 * 60 || r.endMinute <= r.startMinute)
        return QStringLiteral("종료 시간은 시작 시간보다 늦어야 합니다.");
    if (r.people < 1 || r.people > space->capacity)
        return QStringLiteral("%1의 최대 인원은 %2명입니다.").arg(space->name).arg(space->capacity);

    for (const Reservation &other : m_items) {
        // 수정할 때 자기 자신과는 비교하지 않는다.
        if (other.id == r.id || other.space != r.space || other.date != r.date)
            continue;
        // 앞 예약이 끝나는 시각에 바로 시작하는 것은 겹치지 않는 것으로 본다.
        if (r.startMinute < other.endMinute && other.startMinute < r.endMinute) {
            return QStringLiteral("이미 예약된 시간입니다. (%1 %2~%3, %4)")
                .arg(other.space, timeText(other.startMinute), timeText(other.endMinute),
                     other.customer);
        }
    }
    return {};
}

QString ReservationStore::add(Reservation r, int *newId)
{
    r.id = 0;
    const QString error = validate(r);
    if (!error.isEmpty())
        return error;

    r.id = m_nextId++;
    m_items.append(r);
    if (newId)
        *newId = r.id;
    return {};
}

QString ReservationStore::update(const Reservation &r)
{
    const QString error = validate(r);
    if (!error.isEmpty())
        return error;

    for (Reservation &item : m_items) {
        if (item.id == r.id) {
            item = r;
            return {};
        }
    }
    return QStringLiteral("수정할 예약을 찾을 수 없습니다.");
}

bool ReservationStore::remove(int id)
{
    return m_items.removeIf([id](const Reservation &r) { return r.id == id; }) > 0;
}

const Reservation *ReservationStore::find(int id) const
{
    for (const Reservation &r : m_items) {
        if (r.id == id)
            return &r;
    }
    return nullptr;
}

QList<Reservation> ReservationStore::search(const QString &keyword, const QString &space) const
{
    const QString key = keyword.trimmed();
    // 숫자로 검색하면 하이픈이 있든 없든 연락처를 찾을 수 있게 한다.
    static const QRegularExpression phoneLike(QStringLiteral("^[0-9 -]+$"));
    const QString keyDigits = phoneLike.match(key).hasMatch() ? digitsOnly(key) : QString();

    QList<Reservation> result;
    for (const Reservation &r : m_items) {
        if (!space.isEmpty() && r.space != space)
            continue;
        const bool nameHit = r.customer.contains(key, Qt::CaseInsensitive);
        const bool phoneHit = !keyDigits.isEmpty() && digitsOnly(r.phone).contains(keyDigits);
        if (key.isEmpty() || nameHit || phoneHit)
            result.append(r);
    }

    std::sort(result.begin(), result.end(), [](const Reservation &a, const Reservation &b) {
        if (a.date != b.date)
            return a.date < b.date;
        if (a.startMinute != b.startMinute)
            return a.startMinute < b.startMinute;
        return a.id < b.id;
    });
    return result;
}
