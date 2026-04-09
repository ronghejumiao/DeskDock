#pragma once

#include "Models/LaunchCandidate.h"
#include <QVector>

class AppDiscoveryService
{
public:
    QVector<Models::LaunchCandidate> discoverAll() const;
    QVector<Models::LaunchCandidate> discoverStartMenu() const;
    QVector<Models::LaunchCandidate> discoverDesktopShortcuts() const;
    QVector<Models::LaunchCandidate> discoverUwpAppsFolder() const;
    QVector<Models::LaunchCandidate> discoverRegistry() const;
    QVector<Models::LaunchCandidate> discoverShellPlaces() const;

private:
    QString makeKey(const Models::LaunchCandidate& c) const;
};
