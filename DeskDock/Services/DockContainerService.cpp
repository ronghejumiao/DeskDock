#include "Services/DockContainerService.h"

DockContainerService::DockContainerService(DockContainerRepository repository)
    : repository(std::move(repository))
{
}

QVector<Models::DockContainer> DockContainerService::getAll() const
{
    return repository.getAll();
}

std::optional<Models::DockContainer> DockContainerService::getById(const QUuid& id) const
{
    return repository.getById(id);
}

bool DockContainerService::upsert(const Models::DockContainer& container) const
{
    return repository.upsert(container);
}

bool DockContainerService::remove(const QUuid& id) const
{
    return repository.remove(id);
}
