#pragma once

#include "Models/LaunchCandidate.h"
#include <QVector>

namespace Utils
{
    QVector<Models::LaunchCandidate> enumerateRegistryAppPaths();
    QVector<Models::LaunchCandidate> enumerateRegistryUninstall();
}

