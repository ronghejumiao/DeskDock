#pragma once

#include <QDateTime>
#include <QString>
#include <QUuid>
#include <optional>

namespace Models
{
    struct Widget
    {
        QUuid id;
        QString widgetType;
        QString name;
        QString configuration;
        QUuid containerId;
        std::optional<double> positionX;
        std::optional<double> positionY;
        double width = 0.0;
        double height = 0.0;
        bool isEnabled = true;
        QDateTime createdAt;
        QDateTime updatedAt;
    };
}

