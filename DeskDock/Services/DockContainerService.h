#pragma once

#include "Data/DockContainerRepository.h"

class DockContainerService
{
public:
    explicit DockContainerService(DockContainerRepository repository);

    QVector<Models::DockContainer> getAll() const;
    std::optional<Models::DockContainer> getById(const QUuid& id) const;
    bool upsert(const Models::DockContainer& container) const;
    bool remove(const QUuid& id) const;

private:
    DockContainerRepository repository;
};
