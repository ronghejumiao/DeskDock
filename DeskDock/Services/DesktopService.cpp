#include "Services/DesktopService.h"
#include "Utils/Win32Helper.h"

DesktopService::DesktopService()
    : hidden(false)
{
}

void DesktopService::hideDesktopIcons()
{
    if (hidden)
        return;

    bool result = Win32Helper::hideDesktopIcons();
    if (result)
        hidden = true;
}

void DesktopService::showDesktopIcons()
{
    if (!hidden)
        return;

    bool result = Win32Helper::showDesktopIcons();
    if (result)
        hidden = false;
}

bool DesktopService::isHidden() const
{
    return hidden;
}
