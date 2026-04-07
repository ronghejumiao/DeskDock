#pragma once

#include "Services/DockContainerService.h"
#include <QObject>

class ContainerManagerService : public QObject
{
    Q_OBJECT

public:
    explicit ContainerManagerService(DockContainerService dockContainerService, QObject* parent = nullptr);

    QVector<Models::DockContainer> loadContainers() const;
    bool createOrUpdateContainer(const Models::DockContainer& container);
    bool deleteContainer(const QUuid& id);

signals:
    void containerCreated(const Models::DockContainer& container);
    void containerDeleted(const QUuid& id);

private:
    DockContainerService dockContainerService;
};
