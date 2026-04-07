#include "Services/WindowPositionService.h"
#include <QVector>

namespace
{
    bool isPositionValid(const QPoint& pos, const QSize& size, const QRect& bounds, int margin)
    {
        QRect r(pos, size);
        QRect inner = bounds.adjusted(margin, margin, -margin, -margin);
        return inner.contains(r);
    }
}

QPoint WindowPositionService::calculateBestWindowPosition(const QRect& containerRect,
                                                         const QSize& windowSize,
                                                         const QRect& screenBounds,
                                                         int margin)
{
    const QPoint rightPos(containerRect.right() + margin, containerRect.top());
    const QPoint leftPos(containerRect.left() - windowSize.width() - margin, containerRect.top());
    const QPoint topPos(containerRect.left(), containerRect.top() - windowSize.height() - margin);
    const QPoint bottomPos(containerRect.left(), containerRect.bottom() + margin);

    struct Candidate
    {
        QPoint pos;
        int remainingSpace;
    };

    QVector<Candidate> candidates;

    if (isPositionValid(rightPos, windowSize, screenBounds, margin))
    {
        int remaining = screenBounds.right() - (rightPos.x() + windowSize.width());
        candidates.push_back({ rightPos, remaining });
    }
    if (isPositionValid(leftPos, windowSize, screenBounds, margin))
    {
        int remaining = leftPos.x() - margin;
        candidates.push_back({ leftPos, remaining });
    }
    if (isPositionValid(topPos, windowSize, screenBounds, margin))
    {
        int remaining = topPos.y() - margin;
        candidates.push_back({ topPos, remaining });
    }
    if (isPositionValid(bottomPos, windowSize, screenBounds, margin))
    {
        int remaining = screenBounds.bottom() - (bottomPos.y() + windowSize.height());
        candidates.push_back({ bottomPos, remaining });
    }

    if (!candidates.isEmpty())
    {
        Candidate best = candidates.first();
        for (const Candidate& c : candidates)
        {
            if (c.remainingSpace > best.remainingSpace)
                best = c;
        }
        return best.pos;
    }

    QRect inner = screenBounds.adjusted(margin, margin, -margin, -margin);
    int x = containerRect.left();
    int y = containerRect.top();
    if (x + windowSize.width() > inner.right())
        x = inner.right() - windowSize.width();
    if (y + windowSize.height() > inner.bottom())
        y = inner.bottom() - windowSize.height();
    if (x < inner.left())
        x = inner.left();
    if (y < inner.top())
        y = inner.top();
    return QPoint(x, y);
}
