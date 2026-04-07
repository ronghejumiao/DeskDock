#pragma once

#include <QDateTime>
#include <QString>
#include <QUuid>
#include <optional>

namespace Models
{
    struct ContainerItem
    {
        QUuid id;
        QUuid containerId;
        QUuid launchItemId;
        int displayOrder = 0;
        std::optional<double> positionX;
        std::optional<double> positionY;
        QString customName;
        QString customIcon;
        bool isPinned = false;
        QDateTime createdAt;
    };
}

