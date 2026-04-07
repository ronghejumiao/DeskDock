#pragma once

#include "Models/LaunchItem.h"
#include <QString>
#include <optional>

class UserLaunchItemImportService
{
public:
    std::optional<Models::LaunchItem> tryCreateFromUserInput(
        const QString& pathOrUrl,
        const QString& nameOverride = QString(),
        const QString& argumentsOverride = QString(),
        const QString& workingDirectoryOverride = QString(),
        const QString& iconPathOverride = QString()) const;
};

