#pragma once

#include "Models/UserSetting.h"
#include <QSqlDatabase>
#include <QVector>
#include <optional>

class UserSettingRepository
{
public:
    explicit UserSettingRepository(QSqlDatabase db);

    QVector<Models::UserSetting> getAll() const;
    std::optional<Models::UserSetting> getById(const QUuid& id) const;
    std::optional<Models::UserSetting> getByKey(const QString& key) const;
    bool upsert(const Models::UserSetting& setting) const;
    bool remove(const QUuid& id) const;

private:
    QSqlDatabase db;
};

