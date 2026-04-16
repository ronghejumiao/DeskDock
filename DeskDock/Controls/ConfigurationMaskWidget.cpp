#include "Controls/ConfigurationMaskWidget.h"
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QRegion>

ConfigurationMaskWidget::ConfigurationMaskWidget(QWidget* parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_NoSystemBackground, true);
    setAttribute(Qt::WA_TranslucentBackground, true);
    setMouseTracking(true);
    overlayOpacityValue = 0.0;
}

qreal ConfigurationMaskWidget::overlayOpacity() const
{
    return overlayOpacityValue;
}

void ConfigurationMaskWidget::setOverlayOpacity(qreal value)
{
    overlayOpacityValue = qBound<qreal>(0.0, value, 1.0);
    update();
}

void ConfigurationMaskWidget::setContainerRect(const QRect& rect)
{
    if (containerRect == rect)
        return;

    containerRect = rect;
    if (!containerRect.isNull())
    {
        QRect hole = containerRect.adjusted(-2, -2, 2, 2);
        QRegion region(this->rect());
        region = region.subtracted(QRegion(hole));
        setMask(region);
    }
    else
    {
        clearMask();
    }
    update();
}

void ConfigurationMaskWidget::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    QColor overlay(0, 0, 0, qRound(140.0 * overlayOpacityValue));
    QPainterPath path;
    path.addRect(rect());

    if (!containerRect.isNull())
    {
        QPainterPath hole;
        hole.addRoundedRect(containerRect.adjusted(-2, -2, 2, 2), 10, 10);
        path = path.subtracted(hole);
    }

    p.fillPath(path, overlay);
}

void ConfigurationMaskWidget::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton)
        return;
    emit maskClicked();
    event->accept();
}
