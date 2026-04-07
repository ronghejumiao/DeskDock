#pragma once

#include <QDateTime>
#include <QString>
#include <QUuid>
#include <optional>

namespace Models
{
    enum class ContainerMode
    {
        Hover = 0,
        Dock = 1,
    };

    enum class DockSide
    {
        Left = 0,
        Right = 1,
        Top = 2,
        Bottom = 3,
    };

    struct DockContainer
    {
        QUuid id;
        QString name;
        QString description;
        ContainerMode mode = ContainerMode::Hover;
        std::optional<DockSide> dockSide;
        double positionX = 0.0;
        double positionY = 0.0;
        double width = 0.0;
        double height = 0.0;
        int zIndex = 0;
        QString backgroundColor;
        double opacity = 1.0;
        bool isVisible = true;
        QDateTime createdAt;
        QDateTime updatedAt;
    };
}

Q_DECLARE_METATYPE(Models::DockContainer)
