#pragma once

#include "Models/DockContainer.h"
#include <QSqlDatabase>
#include <QVector>
#include <optional>

class DockContainerRepository
{
public:
    explicit DockContainerRepository(QSqlDatabase db);

    QVector<Models::DockContainer> getAll() const;
    std::optional<Models::DockContainer> getById(const QUuid& id) const;
    bool upsert(const Models::DockContainer& container) const;
    bool remove(const QUuid& id) const;

private:
    QSqlDatabase db;
};
