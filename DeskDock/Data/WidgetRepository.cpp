#include "Data/WidgetRepository.h"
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

WidgetRepository::WidgetRepository(QSqlDatabase db)
    : db(std::move(db))
{
}

QVector<Models::Widget> WidgetRepository::getByContainerId(const QUuid& containerId) const
{
    QVector<Models::Widget> result;
    if (!db.isValid() || !db.isOpen())
        return result;

    QSqlQuery q(db);
    q.prepare(
        "SELECT Id, WidgetType, Name, Configuration, ContainerId, PositionX, PositionY, Width, Height, IsEnabled, CreatedAt, UpdatedAt "
        "FROM Widgets WHERE ContainerId = :containerId ORDER BY CreatedAt ASC");
    q.bindValue(":containerId", containerId.toString(QUuid::WithoutBraces));
    if (!q.exec())
        return result;

    while (q.next())
    {
        Models::Widget w;
        w.id = QUuid(q.value(0).toString());
        w.widgetType = q.value(1).toString();
        w.name = q.value(2).toString();
        w.configuration = q.value(3).toString();
        w.containerId = QUuid(q.value(4).toString());
        if (q.isNull(5))
            w.positionX.reset();
        else
            w.positionX = q.value(5).toDouble();
        if (q.isNull(6))
            w.positionY.reset();
        else
            w.positionY = q.value(6).toDouble();
        w.width = q.value(7).toDouble();
        w.height = q.value(8).toDouble();
        w.isEnabled = q.value(9).toInt() != 0;
        w.createdAt = fromIso(q.value(10));
        w.updatedAt = fromIso(q.value(11));
        result.push_back(std::move(w));
    }

    return result;
}

std::optional<Models::Widget> WidgetRepository::getById(const QUuid& id) const
{
    if (!db.isValid() || !db.isOpen())
        return std::nullopt;

    QSqlQuery q(db);
    q.prepare(
        "SELECT Id, WidgetType, Name, Configuration, ContainerId, PositionX, PositionY, Width, Height, IsEnabled, CreatedAt, UpdatedAt "
        "FROM Widgets WHERE Id = :id LIMIT 1");
    q.bindValue(":id", id.toString(QUuid::WithoutBraces));
    if (!q.exec())
        return std::nullopt;
    if (!q.next())
        return std::nullopt;

    Models::Widget w;
    w.id = QUuid(q.value(0).toString());
    w.widgetType = q.value(1).toString();
    w.name = q.value(2).toString();
    w.configuration = q.value(3).toString();
    w.containerId = QUuid(q.value(4).toString());
    if (q.isNull(5))
        w.positionX.reset();
    else
        w.positionX = q.value(5).toDouble();
    if (q.isNull(6))
        w.positionY.reset();
    else
        w.positionY = q.value(6).toDouble();
    w.width = q.value(7).toDouble();
    w.height = q.value(8).toDouble();
    w.isEnabled = q.value(9).toInt() != 0;
    w.createdAt = fromIso(q.value(10));
    w.updatedAt = fromIso(q.value(11));
    return w;
}

bool WidgetRepository::upsert(const Models::Widget& widget) const
{
    if (!db.isValid() || !db.isOpen())
        return false;

    const QString id = widget.id.isNull() ? QUuid::createUuid().toString(QUuid::WithoutBraces)
                                          : widget.id.toString(QUuid::WithoutBraces);
    const QString createdAt = toIso(widget.createdAt);
    const QString updatedAt = toIso(widget.updatedAt.isValid() ? widget.updatedAt : QDateTime::currentDateTimeUtc());

    QSqlQuery q(db);
    q.prepare(
        "INSERT INTO Widgets "
        "(Id, WidgetType, Name, Configuration, ContainerId, PositionX, PositionY, Width, Height, IsEnabled, CreatedAt, UpdatedAt) "
        "VALUES "
        "(:id, :widgetType, :name, :configuration, :containerId, :x, :y, :w, :h, :enabled, :createdAt, :updatedAt) "
        "ON CONFLICT(Id) DO UPDATE SET "
        "WidgetType=excluded.WidgetType, Name=excluded.Name, Configuration=excluded.Configuration, ContainerId=excluded.ContainerId, "
        "PositionX=excluded.PositionX, PositionY=excluded.PositionY, Width=excluded.Width, Height=excluded.Height, "
        "IsEnabled=excluded.IsEnabled, CreatedAt=excluded.CreatedAt, UpdatedAt=excluded.UpdatedAt");

    q.bindValue(":id", id);
    q.bindValue(":widgetType", widget.widgetType);
    q.bindValue(":name", widget.name);
    q.bindValue(
        ":configuration",
        widget.configuration.isEmpty() ? QVariant(QMetaType::fromType<QString>()) : QVariant(widget.configuration));
    q.bindValue(":containerId", widget.containerId.toString(QUuid::WithoutBraces));
    if (widget.positionX.has_value())
        q.bindValue(":x", *widget.positionX);
    else
        q.bindValue(":x", QVariant(QMetaType::fromType<double>()));
    if (widget.positionY.has_value())
        q.bindValue(":y", *widget.positionY);
    else
        q.bindValue(":y", QVariant(QMetaType::fromType<double>()));
    q.bindValue(":w", widget.width);
    q.bindValue(":h", widget.height);
    q.bindValue(":enabled", widget.isEnabled ? 1 : 0);
    q.bindValue(":createdAt", createdAt);
    q.bindValue(":updatedAt", updatedAt);

    return q.exec();
}

bool WidgetRepository::remove(const QUuid& id) const
{
    if (!db.isValid() || !db.isOpen())
        return false;

    QSqlQuery q(db);
    q.prepare("DELETE FROM Widgets WHERE Id = :id");
    q.bindValue(":id", id.toString(QUuid::WithoutBraces));
    return q.exec();
}

bool WidgetRepository::removeByContainerId(const QUuid& containerId) const
{
    if (!db.isValid() || !db.isOpen())
        return false;

    QSqlQuery q(db);
    q.prepare("DELETE FROM Widgets WHERE ContainerId = :containerId");
    q.bindValue(":containerId", containerId.toString(QUuid::WithoutBraces));
    return q.exec();
}

