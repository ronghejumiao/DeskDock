#pragma once

#include "Models/LaunchItem.h"
#include <QSqlDatabase>
#include <QVector>
#include <optional>

class LaunchItemRepository
{
public:
    explicit LaunchItemRepository(QSqlDatabase db);

    QVector<Models::LaunchItem> getAll() const;
    std::optional<Models::LaunchItem> getById(const QUuid& id) const;
    bool upsert(const Models::LaunchItem& item) const;
    bool remove(const QUuid& id) const;

private:
    QSqlDatabase db;
};

