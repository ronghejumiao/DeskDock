#pragma once

#include <QString>
#include <optional>

namespace Utils
{
    struct ShellLinkTarget
    {
        QString targetPath;
        QString arguments;
        QString workingDirectory;
        QString iconPath;
        int iconIndex = 0;
        QString description;
    };

    std::optional<ShellLinkTarget> resolveShellLink(const QString& lnkPath);
}

