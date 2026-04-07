#include "Services/ContainerManagerService.h"

ContainerManagerService::ContainerManagerService(DockContainerService dockContainerService, QObject* parent)
    : QObject(parent)
    , dockContainerService(std::move(dockContainerService))
{
}

QVector<Models::DockContainer> ContainerManagerService::loadContainers() const
{
    return dockContainerService.getAll();
}

bool ContainerManagerService::createOrUpdateContainer(const Models::DockContainer& container)
{
    bool ok = dockContainerService.upsert(container);
    if (ok)
        emit containerCreated(container);
    return ok;
}

bool ContainerManagerService::deleteContainer(const QUuid& id)
{
    bool ok = dockContainerService.remove(id);
    if (ok)
        emit containerDeleted(id);
    return ok;
}
