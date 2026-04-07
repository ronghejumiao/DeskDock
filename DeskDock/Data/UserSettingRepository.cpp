#include "Data/UserSettingRepository.h"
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

UserSettingRepository::UserSettingRepository(QSqlDatabase db)
    : db(std::move(db))
{
}

QVector<Models::UserSetting> UserSettingRepository::getAll() const
{
    QVector<Models::UserSetting> result;
    if (!db.isValid() || !db.isOpen())
        return result;

    QSqlQuery q(db);
    q.prepare("SELECT Id, SettingKey, SettingValue, SettingType, Category, Description, CreatedAt, UpdatedAt FROM UserSettings "
              "ORDER BY Category ASC, SettingKey ASC");
    if (!q.exec())
        return result;

    while (q.next())
    {
        Models::UserSetting s;
        s.id = QUuid(q.value(0).toString());
        s.settingKey = q.value(1).toString();
        s.settingValue = q.value(2).toString();
        s.settingType = q.value(3).toString();
        s.category = q.value(4).toString();
        s.description = q.value(5).toString();
        s.createdAt = fromIso(q.value(6));
        s.updatedAt = fromIso(q.value(7));
        result.push_back(std::move(s));
    }

    return result;
}

std::optional<Models::UserSetting> UserSettingRepository::getById(const QUuid& id) const
{
    if (!db.isValid() || !db.isOpen())
        return std::nullopt;

    QSqlQuery q(db);
    q.prepare("SELECT Id, SettingKey, SettingValue, SettingType, Category, Description, CreatedAt, UpdatedAt FROM UserSettings "
              "WHERE Id = :id LIMIT 1");
    q.bindValue(":id", id.toString(QUuid::WithoutBraces));
    if (!q.exec())
        return std::nullopt;
    if (!q.next())
        return std::nullopt;

    Models::UserSetting s;
    s.id = QUuid(q.value(0).toString());
    s.settingKey = q.value(1).toString();
    s.settingValue = q.value(2).toString();
    s.settingType = q.value(3).toString();
    s.category = q.value(4).toString();
    s.description = q.value(5).toString();
    s.createdAt = fromIso(q.value(6));
    s.updatedAt = fromIso(q.value(7));
    return s;
}

std::optional<Models::UserSetting> UserSettingRepository::getByKey(const QString& key) const
{
    if (!db.isValid() || !db.isOpen())
        return std::nullopt;

    QSqlQuery q(db);
    q.prepare("SELECT Id, SettingKey, SettingValue, SettingType, Category, Description, CreatedAt, UpdatedAt FROM UserSettings "
              "WHERE SettingKey = :key LIMIT 1");
    q.bindValue(":key", key);
    if (!q.exec())
        return std::nullopt;
    if (!q.next())
        return std::nullopt;

    Models::UserSetting s;
    s.id = QUuid(q.value(0).toString());
    s.settingKey = q.value(1).toString();
    s.settingValue = q.value(2).toString();
    s.settingType = q.value(3).toString();
    s.category = q.value(4).toString();
    s.description = q.value(5).toString();
    s.createdAt = fromIso(q.value(6));
    s.updatedAt = fromIso(q.value(7));
    return s;
}

bool UserSettingRepository::upsert(const Models::UserSetting& setting) const
{
    if (!db.isValid() || !db.isOpen())
        return false;

    const QString id = setting.id.isNull() ? QUuid::createUuid().toString(QUuid::WithoutBraces)
                                           : setting.id.toString(QUuid::WithoutBraces);
    const QString createdAt = toIso(setting.createdAt);
    const QString updatedAt = toIso(setting.updatedAt.isValid() ? setting.updatedAt : QDateTime::currentDateTimeUtc());

    QSqlQuery q(db);
    q.prepare(
        "INSERT INTO UserSettings "
        "(Id, SettingKey, SettingValue, SettingType, Category, Description, CreatedAt, UpdatedAt) "
        "VALUES "
        "(:id, :key, :value, :type, :category, :desc, :createdAt, :updatedAt) "
        "ON CONFLICT(Id) DO UPDATE SET "
        "SettingKey=excluded.SettingKey, SettingValue=excluded.SettingValue, SettingType=excluded.SettingType, "
        "Category=excluded.Category, Description=excluded.Description, CreatedAt=excluded.CreatedAt, UpdatedAt=excluded.UpdatedAt");

    q.bindValue(":id", id);
    q.bindValue(":key", setting.settingKey);
    q.bindValue(":value", setting.settingValue);
    q.bindValue(":type", setting.settingType);
    q.bindValue(":category", setting.category);
    q.bindValue(":desc", setting.description.isEmpty() ? QVariant(QMetaType::fromType<QString>()) : QVariant(setting.description));
    q.bindValue(":createdAt", createdAt);
    q.bindValue(":updatedAt", updatedAt);

    return q.exec();
}

bool UserSettingRepository::remove(const QUuid& id) const
{
    if (!db.isValid() || !db.isOpen())
        return false;

    QSqlQuery q(db);
    q.prepare("DELETE FROM UserSettings WHERE Id = :id");
    q.bindValue(":id", id.toString(QUuid::WithoutBraces));
    return q.exec();
}

