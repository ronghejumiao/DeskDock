#pragma once

#include <QByteArray>
#include <QString>

namespace Models
{
    enum class LaunchSource
    {
        StartMenu = 0,
        DesktopShortcut = 1,
        UwpAppsFolder = 2,
        RegistryAppPaths = 3,
        RegistryUninstall = 4,
        ShellPlace = 5,
    };

    struct LaunchCandidate
    {
        QString name;
        QString filePath;
        QString arguments;
        QString workingDirectory;
        QString iconPath;
        QByteArray iconData;
        LaunchSource source = LaunchSource::StartMenu;
        QString sourceId;
    };
}
