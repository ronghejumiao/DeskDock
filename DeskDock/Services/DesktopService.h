#pragma once

class DesktopService
{
public:
    DesktopService();

    void hideDesktopIcons();
    void showDesktopIcons();

    bool isHidden() const;

private:
    bool hidden;
};

