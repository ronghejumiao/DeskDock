#pragma once

#include "Models/ContainerItem.h"
#include <QSqlDatabase>
#include <QVector>
#include <optional>

class ContainerItemRepository
{
public:
    explicit ContainerItemRepository(QSqlDatabase db);

    QVector<Models::ContainerItem> getByContainerId(const QUuid& containerId) const;
    std::optional<Models::ContainerItem> getById(const QUuid& id) const;
    bool upsert(const Models::ContainerItem& item) const;
    bool remove(const QUuid& id) const;
    bool removeByContainerId(const QUuid& containerId) const;

private:
    QSqlDatabase db;
};

