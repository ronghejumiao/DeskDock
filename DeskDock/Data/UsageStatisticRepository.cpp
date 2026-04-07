#include "Data/UsageStatisticRepository.h"
#include <QDateTime>
#include <QMetaType>
#include <QSqlQuery>
#include <QVariant>

namespace
{
    QString toIso(const QDateTime& dt)
    {
        if (!dt.isValid())
            return QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
        return dt.toUTC().toString(Qt::ISODateWithMs);
    }

    QDateTime fromIso(const QVariant& v)
    {
        const QString s = v.toString();
        QDateTime dt = QDateTime::fromString(s, Qt::ISODateWithMs);
        if (!dt.isValid())
            dt = QDateTime::fromString(s, Qt::ISODate);
        if (dt.isValid() && dt.timeSpec() == Qt::LocalTime)
            dt = dt.toUTC();
        return dt;
    }
}

UsageStatisticRepository::UsageStatisticRepository(QSqlDatabase db)
    : db(std::move(db))
{
}

QVector<Models::UsageStatistic> UsageStatisticRepository::getByLaunchItemId(const QUuid& launchItemId) const
{
    QVector<Models::UsageStatistic> result;
    if (!db.isValid() || !db.isOpen())
        return result;

    QSqlQuery q(db);
    q.prepare(
        "SELECT Id, LaunchItemId, LaunchDate, LaunchCount, TotalUsageTime, LastLaunchedAt "
        "FROM UsageStatistics WHERE LaunchItemId = :launchItemId ORDER BY LaunchDate ASC");
    q.bindValue(":launchItemId", launchItemId.toString(QUuid::WithoutBraces));
    if (!q.exec())
        return result;

    while (q.next())
    {
        Models::UsageStatistic s;
        s.id = QUuid(q.value(0).toString());
        s.launchItemId = QUuid(q.value(1).toString());
        s.launchDate = QDate::fromString(q.value(2).toString(), Qt::ISODate);
        s.launchCount = q.value(3).toInt();
        s.totalUsageTime = q.value(4).toLongLong();
        s.lastLaunchedAt = q.isNull(5) ? QDateTime() : fromIso(q.value(5));
        result.push_back(std::move(s));
    }

    return result;
}

std::optional<Models::UsageStatistic> UsageStatisticRepository::getById(const QUuid& id) const
{
    if (!db.isValid() || !db.isOpen())
        return std::nullopt;

    QSqlQuery q(db);
    q.prepare(
        "SELECT Id, LaunchItemId, LaunchDate, LaunchCount, TotalUsageTime, LastLaunchedAt "
        "FROM UsageStatistics WHERE Id = :id LIMIT 1");
    q.bindValue(":id", id.toString(QUuid::WithoutBraces));
    if (!q.exec())
        return std::nullopt;
    if (!q.next())
        return std::nullopt;

    Models::UsageStatistic s;
    s.id = QUuid(q.value(0).toString());
    s.launchItemId = QUuid(q.value(1).toString());
    s.launchDate = QDate::fromString(q.value(2).toString(), Qt::ISODate);
    s.launchCount = q.value(3).toInt();
    s.totalUsageTime = q.value(4).toLongLong();
    s.lastLaunchedAt = q.isNull(5) ? QDateTime() : fromIso(q.value(5));
    return s;
}

bool UsageStatisticRepository::upsert(const Models::UsageStatistic& stat) const
{
    if (!db.isValid() || !db.isOpen())
        return false;

    const QString id = stat.id.isNull() ? QUuid::createUuid().toString(QUuid::WithoutBraces)
                                        : stat.id.toString(QUuid::WithoutBraces);

    QSqlQuery q(db);
    q.prepare(
        "INSERT INTO UsageStatistics "
        "(Id, LaunchItemId, LaunchDate, LaunchCount, TotalUsageTime, LastLaunchedAt) "
        "VALUES "
        "(:id, :launchItemId, :launchDate, :launchCount, :totalUsageTime, :lastLaunchedAt) "
        "ON CONFLICT(Id) DO UPDATE SET "
        "LaunchItemId=excluded.LaunchItemId, LaunchDate=excluded.LaunchDate, LaunchCount=excluded.LaunchCount, "
        "TotalUsageTime=excluded.TotalUsageTime, LastLaunchedAt=excluded.LastLaunchedAt");

    q.bindValue(":id", id);
    q.bindValue(":launchItemId", stat.launchItemId.toString(QUuid::WithoutBraces));
    q.bindValue(":launchDate", stat.launchDate.toString(Qt::ISODate));
    q.bindValue(":launchCount", stat.launchCount);
    q.bindValue(":totalUsageTime", stat.totalUsageTime);
    q.bindValue(
        ":lastLaunchedAt",
        stat.lastLaunchedAt.isValid() ? QVariant(toIso(stat.lastLaunchedAt)) : QVariant(QMetaType::fromType<QString>()));

    return q.exec();
}

bool UsageStatisticRepository::remove(const QUuid& id) const
{
    if (!db.isValid() || !db.isOpen())
        return false;

    QSqlQuery q(db);
    q.prepare("DELETE FROM UsageStatistics WHERE Id = :id");
    q.bindValue(":id", id.toString(QUuid::WithoutBraces));
    return q.exec();
}

bool UsageStatisticRepository::removeByLaunchItemId(const QUuid& launchItemId) const
{
    if (!db.isValid() || !db.isOpen())
        return false;

    QSqlQuery q(db);
    q.prepare("DELETE FROM UsageStatistics WHERE LaunchItemId = :launchItemId");
    q.bindValue(":launchItemId", launchItemId.toString(QUuid::WithoutBraces));
    return q.exec();
}

