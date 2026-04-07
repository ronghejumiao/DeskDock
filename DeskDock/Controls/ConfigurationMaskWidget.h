#pragma once

#include <QRect>
#include <QWidget>

class ConfigurationMaskWidget : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(qreal overlayOpacity READ overlayOpacity WRITE setOverlayOpacity)

public:
    explicit ConfigurationMaskWidget(QWidget* parent = nullptr);

    void setContainerRect(const QRect& rect);
    qreal overlayOpacity() const;
    void setOverlayOpacity(qreal value);

signals:
    void maskClicked();

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    QRect containerRect;
    qreal overlayOpacityValue = 1.0;
};
