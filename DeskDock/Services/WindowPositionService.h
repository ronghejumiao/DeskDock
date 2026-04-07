#pragma once

#include <QPoint>
#include <QRect>
#include <QSize>

class WindowPositionService
{
public:
    static QPoint calculateBestWindowPosition(const QRect& containerRect,
                                              const QSize& windowSize,
                                              const QRect& screenBounds,
                                              int margin = 10);
};

