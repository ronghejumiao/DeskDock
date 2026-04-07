#pragma once

#include <QString>

namespace Win32Helper
{
    bool hideDesktopIcons();
    bool showDesktopIcons();
    int recommendedRightBleed(int desktopWidth);
    int lastRightBleed();
    void attachWindowToDesktopHost(unsigned long long windowId);
    void ensureAttachedWindowVisible(unsigned long long windowId);

    bool shellOpen(const wchar_t* fileOrUrl,
                   const wchar_t* parameters = nullptr,
                   const wchar_t* workingDirectory = nullptr,
                   const wchar_t* verb = nullptr,
                   int showCmd = 1);

    bool shellOpen(const QString& fileOrUrl,
                   const QString& parameters = QString(),
                   const QString& workingDirectory = QString(),
                   const QString& verb = QString(),
                   int showCmd = 1);
}
