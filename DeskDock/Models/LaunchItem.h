#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QString>
#include <QUuid>

namespace Models
{
    struct LaunchItem
    {
        QUuid id;
        QString name;
        QString filePath;
        QString arguments;
        QString workingDirectory;
        QString iconPath;
        QByteArray iconData;
        QString description;
        QString category;
        QString tags;
        int launchCount = 0;
        QDateTime lastLaunchedAt;
        QDateTime createdAt;
        QDateTime updatedAt;
    };
}

