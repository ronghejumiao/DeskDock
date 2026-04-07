#include "Data/ContainerItemRepository.h"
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

ContainerItemRepository::ContainerItemRepository(QSqlDatabase db)
    : db(std::move(db))
{
}

QVector<Models::ContainerItem> ContainerItemRepository::getByContainerId(const QUuid& containerId) const
{
    QVector<Models::ContainerItem> result;
    if (!db.isValid() || !db.isOpen())
        return result;

    QSqlQuery q(db);
    q.prepare(
        "SELECT Id, ContainerId, LaunchItemId, DisplayOrder, PositionX, PositionY, CustomName, CustomIcon, IsPinned, CreatedAt "
        "FROM ContainerItems WHERE ContainerId = :containerId ORDER BY DisplayOrder ASC, CreatedAt ASC");
    q.bindValue(":containerId", containerId.toString(QUuid::WithoutBraces));
    if (!q.exec())
        return result;

    while (q.next())
    {
        Models::ContainerItem item;
        item.id = QUuid(q.value(0).toString());
        item.containerId = QUuid(q.value(1).toString());
        item.launchItemId = QUuid(q.value(2).toString());
        item.displayOrder = q.value(3).toInt();
        if (q.isNull(4))
            item.positionX.reset();
        else
            item.positionX = q.value(4).toDouble();
        if (q.isNull(5))
            item.positionY.reset();
        else
            item.positionY = q.value(5).toDouble();
        item.customName = q.value(6).toString();
        item.customIcon = q.value(7).toString();
        item.isPinned = q.value(8).toInt() != 0;
        item.createdAt = fromIso(q.value(9));
        result.push_back(std::move(item));
    }

    return result;
}

std::optional<Models::ContainerItem> ContainerItemRepository::getById(const QUuid& id) const
{
    if (!db.isValid() || !db.isOpen())
        return std::nullopt;

    QSqlQuery q(db);
    q.prepare(
        "SELECT Id, ContainerId, LaunchItemId, DisplayOrder, PositionX, PositionY, CustomName, CustomIcon, IsPinned, CreatedAt "
        "FROM ContainerItems WHERE Id = :id LIMIT 1");
    q.bindValue(":id", id.toString(QUuid::WithoutBraces));
    if (!q.exec())
        return std::nullopt;
    if (!q.next())
        return std::nullopt;

    Models::ContainerItem item;
    item.id = QUuid(q.value(0).toString());
    item.containerId = QUuid(q.value(1).toString());
    item.launchItemId = QUuid(q.value(2).toString());
    item.displayOrder = q.value(3).toInt();
    if (q.isNull(4))
        item.positionX.reset();
    else
        item.positionX = q.value(4).toDouble();
    if (q.isNull(5))
        item.positionY.reset();
    else
        item.positionY = q.value(5).toDouble();
    item.customName = q.value(6).toString();
    item.customIcon = q.value(7).toString();
    item.isPinned = q.value(8).toInt() != 0;
    item.createdAt = fromIso(q.value(9));
    return item;
}

bool ContainerItemRepository::upsert(const Models::ContainerItem& item) const
{
    if (!db.isValid() || !db.isOpen())
        return false;

    const QString id = item.id.isNull() ? QUuid::createUuid().toString(QUuid::WithoutBraces)
                                        : item.id.toString(QUuid::WithoutBraces);
    const QString createdAt = toIso(item.createdAt);

    QSqlQuery q(db);
    q.prepare(
        "INSERT INTO ContainerItems "
        "(Id, ContainerId, LaunchItemId, DisplayOrder, PositionX, PositionY, CustomName, CustomIcon, IsPinned, CreatedAt) "
        "VALUES "
        "(:id, :containerId, :launchItemId, :displayOrder, :x, :y, :customName, :customIcon, :isPinned, :createdAt) "
        "ON CONFLICT(Id) DO UPDATE SET "
        "ContainerId=excluded.ContainerId, LaunchItemId=excluded.LaunchItemId, DisplayOrder=excluded.DisplayOrder, "
        "PositionX=excluded.PositionX, PositionY=excluded.PositionY, CustomName=excluded.CustomName, CustomIcon=excluded.CustomIcon, "
        "IsPinned=excluded.IsPinned, CreatedAt=excluded.CreatedAt");

    q.bindValue(":id", id);
    q.bindValue(":containerId", item.containerId.toString(QUuid::WithoutBraces));
    q.bindValue(":launchItemId", item.launchItemId.toString(QUuid::WithoutBraces));
    q.bindValue(":displayOrder", item.displayOrder);
    if (item.positionX.has_value())
        q.bindValue(":x", *item.positionX);
    else
        q.bindValue(":x", QVariant(QMetaType::fromType<double>()));
    if (item.positionY.has_value())
        q.bindValue(":y", *item.positionY);
    else
        q.bindValue(":y", QVariant(QMetaType::fromType<double>()));
    q.bindValue(":customName", item.customName.isEmpty() ? QVariant(QMetaType::fromType<QString>()) : QVariant(item.customName));
    q.bindValue(":customIcon", item.customIcon.isEmpty() ? QVariant(QMetaType::fromType<QString>()) : QVariant(item.customIcon));
    q.bindValue(":isPinned", item.isPinned ? 1 : 0);
    q.bindValue(":createdAt", createdAt);

    return q.exec();
}

bool ContainerItemRepository::remove(const QUuid& id) const
{
    if (!db.isValid() || !db.isOpen())
        return false;

    QSqlQuery q(db);
    q.prepare("DELETE FROM ContainerItems WHERE Id = :id");
    q.bindValue(":id", id.toString(QUuid::WithoutBraces));
    return q.exec();
}

bool ContainerItemRepository::removeByContainerId(const QUuid& containerId) const
{
    if (!db.isValid() || !db.isOpen())
        return false;

    QSqlQuery q(db);
    q.prepare("DELETE FROM ContainerItems WHERE ContainerId = :containerId");
    q.bindValue(":containerId", containerId.toString(QUuid::WithoutBraces));
    return q.exec();
}

