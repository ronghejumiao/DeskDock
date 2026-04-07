#include "Data/DockContainerRepository.h"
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

DockContainerRepository::DockContainerRepository(QSqlDatabase db)
    : db(std::move(db))
{
}

QVector<Models::DockContainer> DockContainerRepository::getAll() const
{
    QVector<Models::DockContainer> result;
    if (!db.isValid() || !db.isOpen())
        return result;

    QSqlQuery q(db);
    q.prepare(
        "SELECT Id, Name, Description, Mode, DockSide, PositionX, PositionY, Width, Height, ZIndex, "
        "BackgroundColor, Opacity, IsVisible, CreatedAt, UpdatedAt "
        "FROM DockContainers ORDER BY ZIndex ASC");
    if (!q.exec())
        return result;

    while (q.next())
    {
        Models::DockContainer c;
        c.id = QUuid(q.value(0).toString());
        c.name = q.value(1).toString();
        c.description = q.value(2).toString();
        c.mode = static_cast<Models::ContainerMode>(q.value(3).toInt());
        if (q.isNull(4))
            c.dockSide.reset();
        else
            c.dockSide = static_cast<Models::DockSide>(q.value(4).toInt());
        c.positionX = q.value(5).toDouble();
        c.positionY = q.value(6).toDouble();
        c.width = q.value(7).toDouble();
        c.height = q.value(8).toDouble();
        c.zIndex = q.value(9).toInt();
        c.backgroundColor = q.value(10).toString();
        c.opacity = q.value(11).toDouble();
        c.isVisible = q.value(12).toInt() != 0;
        c.createdAt = fromIso(q.value(13));
        c.updatedAt = fromIso(q.value(14));
        result.push_back(std::move(c));
    }

    return result;
}

std::optional<Models::DockContainer> DockContainerRepository::getById(const QUuid& id) const
{
    if (!db.isValid() || !db.isOpen())
        return std::nullopt;

    QSqlQuery q(db);
    q.prepare(
        "SELECT Id, Name, Description, Mode, DockSide, PositionX, PositionY, Width, Height, ZIndex, "
        "BackgroundColor, Opacity, IsVisible, CreatedAt, UpdatedAt "
        "FROM DockContainers WHERE Id = :id LIMIT 1");
    q.bindValue(":id", id.toString(QUuid::WithoutBraces));
    if (!q.exec())
        return std::nullopt;
    if (!q.next())
        return std::nullopt;

    Models::DockContainer c;
    c.id = QUuid(q.value(0).toString());
    c.name = q.value(1).toString();
    c.description = q.value(2).toString();
    c.mode = static_cast<Models::ContainerMode>(q.value(3).toInt());
    if (q.isNull(4))
        c.dockSide.reset();
    else
        c.dockSide = static_cast<Models::DockSide>(q.value(4).toInt());
    c.positionX = q.value(5).toDouble();
    c.positionY = q.value(6).toDouble();
    c.width = q.value(7).toDouble();
    c.height = q.value(8).toDouble();
    c.zIndex = q.value(9).toInt();
    c.backgroundColor = q.value(10).toString();
    c.opacity = q.value(11).toDouble();
    c.isVisible = q.value(12).toInt() != 0;
    c.createdAt = fromIso(q.value(13));
    c.updatedAt = fromIso(q.value(14));
    return c;
}

bool DockContainerRepository::upsert(const Models::DockContainer& container) const
{
    if (!db.isValid() || !db.isOpen())
        return false;

    const QString id = container.id.isNull() ? QUuid::createUuid().toString(QUuid::WithoutBraces)
                                             : container.id.toString(QUuid::WithoutBraces);
    const QString createdAt = toIso(container.createdAt);
    const QString updatedAt = toIso(container.updatedAt.isValid() ? container.updatedAt : QDateTime::currentDateTimeUtc());

    QSqlQuery q(db);
    q.prepare(
        "INSERT INTO DockContainers "
        "(Id, Name, Description, Mode, DockSide, PositionX, PositionY, Width, Height, ZIndex, BackgroundColor, Opacity, IsVisible, CreatedAt, UpdatedAt) "
        "VALUES "
        "(:id, :name, :desc, :mode, :dockSide, :x, :y, :w, :h, :z, :bg, :opacity, :visible, :createdAt, :updatedAt) "
        "ON CONFLICT(Id) DO UPDATE SET "
        "Name=excluded.Name, Description=excluded.Description, Mode=excluded.Mode, DockSide=excluded.DockSide, "
        "PositionX=excluded.PositionX, PositionY=excluded.PositionY, Width=excluded.Width, Height=excluded.Height, "
        "ZIndex=excluded.ZIndex, BackgroundColor=excluded.BackgroundColor, Opacity=excluded.Opacity, IsVisible=excluded.IsVisible, "
        "CreatedAt=excluded.CreatedAt, UpdatedAt=excluded.UpdatedAt");

    q.bindValue(":id", id);
    q.bindValue(":name", container.name);
    q.bindValue(":desc", container.description.isEmpty() ? QVariant(QMetaType::fromType<QString>()) : QVariant(container.description));
    q.bindValue(":mode", static_cast<int>(container.mode));
    if (container.dockSide.has_value())
        q.bindValue(":dockSide", static_cast<int>(*container.dockSide));
    else
        q.bindValue(":dockSide", QVariant(QMetaType::fromType<int>()));
    q.bindValue(":x", container.positionX);
    q.bindValue(":y", container.positionY);
    q.bindValue(":w", container.width);
    q.bindValue(":h", container.height);
    q.bindValue(":z", container.zIndex);
    q.bindValue(":bg", container.backgroundColor.isEmpty() ? QVariant(QMetaType::fromType<QString>()) : QVariant(container.backgroundColor));
    q.bindValue(":opacity", container.opacity);
    q.bindValue(":visible", container.isVisible ? 1 : 0);
    q.bindValue(":createdAt", createdAt);
    q.bindValue(":updatedAt", updatedAt);

    return q.exec();
}

bool DockContainerRepository::remove(const QUuid& id) const
{
    if (!db.isValid() || !db.isOpen())
        return false;

    QSqlQuery q(db);
    q.prepare("DELETE FROM DockContainers WHERE Id = :id");
    q.bindValue(":id", id.toString(QUuid::WithoutBraces));
    return q.exec();
}
