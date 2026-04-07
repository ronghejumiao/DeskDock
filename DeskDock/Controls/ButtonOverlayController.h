#pragma once

#include <QObject>

class QGridLayout;
class QHBoxLayout;
class QPushButton;
class QWidget;

class ButtonContainerWidget;

class ButtonOverlayController : public QObject
{
    Q_OBJECT

public:
    ButtonOverlayController(QWidget* desktopRoot, QGridLayout* rootLayout, QObject* parent = nullptr);

    ButtonContainerWidget* buttonContainer() const;
    bool isAnimating() const;

    void raiseAll();
    void refreshOverlayForScreen();

private:
    void updateOverlayMargins();
    void updateButtonOverlayGeometry();
    void setButtonOverlayCollapsed(bool collapse, bool animated);

    QWidget* desktopRoot;
    QWidget* overlayTopRight;
    QHBoxLayout* overlayTopRightLayout;
    QWidget* buttonOverlayRoot;
    ButtonContainerWidget* container;
    QPushButton* collapseButton;
    QPushButton* expandButton;
    int overlayPadding;
    int bleedRight;
    bool collapsed;
    bool topAlignedWhenCollapsed;
    bool animating;
};
