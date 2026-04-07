#pragma once

#include "Models/UsageStatistic.h"
#include <QSqlDatabase>
#include <QVector>
#include <optional>

class UsageStatisticRepository
{
public:
    explicit UsageStatisticRepository(QSqlDatabase db);

    QVector<Models::UsageStatistic> getByLaunchItemId(const QUuid& launchItemId) const;
    std::optional<Models::UsageStatistic> getById(const QUuid& id) const;
    bool upsert(const Models::UsageStatistic& stat) const;
    bool remove(const QUuid& id) const;
    bool removeByLaunchItemId(const QUuid& launchItemId) const;

private:
    QSqlDatabase db;
};

