#include "Data/LaunchItemRepository.h"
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

LaunchItemRepository::LaunchItemRepository(QSqlDatabase db)
    : db(std::move(db))
{
}

QVector<Models::LaunchItem> LaunchItemRepository::getAll() const
{
    QVector<Models::LaunchItem> result;
    if (!db.isValid() || !db.isOpen())
        return result;

    QSqlQuery q(db);
    q.prepare(
        "SELECT Id, Name, FilePath, Arguments, WorkingDirectory, IconPath, IconData, Description, Category, Tags, "
        "LaunchCount, LastLaunchedAt, CreatedAt, UpdatedAt "
        "FROM LaunchItems ORDER BY Name ASC");
    if (!q.exec())
        return result;

    while (q.next())
    {
        Models::LaunchItem item;
        item.id = QUuid(q.value(0).toString());
        item.name = q.value(1).toString();
        item.filePath = q.value(2).toString();
        item.arguments = q.value(3).toString();
        item.workingDirectory = q.value(4).toString();
        item.iconPath = q.value(5).toString();
        item.iconData = q.value(6).toByteArray();
        item.description = q.value(7).toString();
        item.category = q.value(8).toString();
        item.tags = q.value(9).toString();
        item.launchCount = q.value(10).toInt();
        item.lastLaunchedAt = q.isNull(11) ? QDateTime() : fromIso(q.value(11));
        item.createdAt = fromIso(q.value(12));
        item.updatedAt = fromIso(q.value(13));
        result.push_back(std::move(item));
    }

    return result;
}

std::optional<Models::LaunchItem> LaunchItemRepository::getById(const QUuid& id) const
{
    if (!db.isValid() || !db.isOpen())
        return std::nullopt;

    QSqlQuery q(db);
    q.prepare(
        "SELECT Id, Name, FilePath, Arguments, WorkingDirectory, IconPath, IconData, Description, Category, Tags, "
        "LaunchCount, LastLaunchedAt, CreatedAt, UpdatedAt "
        "FROM LaunchItems WHERE Id = :id LIMIT 1");
    q.bindValue(":id", id.toString(QUuid::WithoutBraces));
    if (!q.exec())
        return std::nullopt;
    if (!q.next())
        return std::nullopt;

    Models::LaunchItem item;
    item.id = QUuid(q.value(0).toString());
    item.name = q.value(1).toString();
    item.filePath = q.value(2).toString();
    item.arguments = q.value(3).toString();
    item.workingDirectory = q.value(4).toString();
    item.iconPath = q.value(5).toString();
    item.iconData = q.value(6).toByteArray();
    item.description = q.value(7).toString();
    item.category = q.value(8).toString();
    item.tags = q.value(9).toString();
    item.launchCount = q.value(10).toInt();
    item.lastLaunchedAt = q.isNull(11) ? QDateTime() : fromIso(q.value(11));
    item.createdAt = fromIso(q.value(12));
    item.updatedAt = fromIso(q.value(13));
    return item;
}

bool LaunchItemRepository::upsert(const Models::LaunchItem& item) const
{
    if (!db.isValid() || !db.isOpen())
        return false;

    const QString id = item.id.isNull() ? QUuid::createUuid().toString(QUuid::WithoutBraces)
                                        : item.id.toString(QUuid::WithoutBraces);
    const QString createdAt = toIso(item.createdAt);
    const QString updatedAt = toIso(item.updatedAt.isValid() ? item.updatedAt : QDateTime::currentDateTimeUtc());

    QSqlQuery q(db);
    q.prepare(
        "INSERT INTO LaunchItems "
        "(Id, Name, FilePath, Arguments, WorkingDirectory, IconPath, IconData, Description, Category, Tags, "
        "LaunchCount, LastLaunchedAt, CreatedAt, UpdatedAt) "
        "VALUES "
        "(:id, :name, :filePath, :args, :cwd, :iconPath, :iconData, :desc, :category, :tags, "
        ":launchCount, :lastLaunchedAt, :createdAt, :updatedAt) "
        "ON CONFLICT(Id) DO UPDATE SET "
        "Name=excluded.Name, FilePath=excluded.FilePath, Arguments=excluded.Arguments, WorkingDirectory=excluded.WorkingDirectory, "
        "IconPath=excluded.IconPath, IconData=excluded.IconData, Description=excluded.Description, Category=excluded.Category, Tags=excluded.Tags, "
        "LaunchCount=excluded.LaunchCount, LastLaunchedAt=excluded.LastLaunchedAt, CreatedAt=excluded.CreatedAt, UpdatedAt=excluded.UpdatedAt");

    q.bindValue(":id", id);
    q.bindValue(":name", item.name);
    q.bindValue(":filePath", item.filePath);
    q.bindValue(":args", item.arguments.isEmpty() ? QVariant(QMetaType::fromType<QString>()) : QVariant(item.arguments));
    q.bindValue(":cwd", item.workingDirectory.isEmpty() ? QVariant(QMetaType::fromType<QString>()) : QVariant(item.workingDirectory));
    q.bindValue(":iconPath", item.iconPath.isEmpty() ? QVariant(QMetaType::fromType<QString>()) : QVariant(item.iconPath));
    q.bindValue(":iconData", item.iconData.isEmpty() ? QVariant(QMetaType::fromType<QByteArray>()) : QVariant(item.iconData));
    q.bindValue(":desc", item.description.isEmpty() ? QVariant(QMetaType::fromType<QString>()) : QVariant(item.description));
    q.bindValue(":category", item.category.isEmpty() ? QVariant(QMetaType::fromType<QString>()) : QVariant(item.category));
    q.bindValue(":tags", item.tags.isEmpty() ? QVariant(QMetaType::fromType<QString>()) : QVariant(item.tags));
    q.bindValue(":launchCount", item.launchCount);
    q.bindValue(
        ":lastLaunchedAt",
        item.lastLaunchedAt.isValid() ? QVariant(toIso(item.lastLaunchedAt)) : QVariant(QMetaType::fromType<QString>()));
    q.bindValue(":createdAt", createdAt);
    q.bindValue(":updatedAt", updatedAt);

    return q.exec();
}

bool LaunchItemRepository::remove(const QUuid& id) const
{
    if (!db.isValid() || !db.isOpen())
        return false;

    QSqlQuery q(db);
    q.prepare("DELETE FROM LaunchItems WHERE Id = :id");
    q.bindValue(":id", id.toString(QUuid::WithoutBraces));
    return q.exec();
}

