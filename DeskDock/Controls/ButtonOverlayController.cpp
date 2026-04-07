#include "ButtonOverlayController.h"

#include "ButtonContainerWidget.h"
#include "Utils/Win32Helper.h"

#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QPainter>
#include <QParallelAnimationGroup>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QScreen>
#include <QVariant>

namespace
{
    QIcon createArrowIcon(const QColor& color, bool up)
    {
        constexpr int iconSize = 18;
        QPixmap pixmap(iconSize, iconSize);
        pixmap.fill(Qt::transparent);

        QPainter p(&pixmap);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setPen(Qt::NoPen);
        p.setBrush(color);

        QPolygon polygon;
        if (up)
            polygon << QPoint(iconSize / 2, 3) << QPoint(3, iconSize - 3) << QPoint(iconSize - 3, iconSize - 3);
        else
            polygon << QPoint(3, 3) << QPoint(iconSize - 3, 3) << QPoint(iconSize / 2, iconSize - 3);

        p.drawPolygon(polygon);
        return QIcon(pixmap);
    }

}

ButtonOverlayController::ButtonOverlayController(QWidget* desktopRoot, QGridLayout* rootLayout, QObject* parent)
    : QObject(parent)
    , desktopRoot(desktopRoot)
    , overlayTopRight(nullptr)
    , overlayTopRightLayout(nullptr)
    , buttonOverlayRoot(nullptr)
    , container(nullptr)
    , collapseButton(nullptr)
    , expandButton(nullptr)
    , overlayPadding(16)
    , bleedRight(0)
    , collapsed(false)
    , topAlignedWhenCollapsed(false)
    , animating(false)
{
    overlayTopRight = new QWidget(desktopRoot);
    overlayTopRightLayout = new QHBoxLayout(overlayTopRight);
    overlayTopRightLayout->setSpacing(0);
    overlayTopRightLayout->setContentsMargins(0, 0, 0, 0);
    if (rootLayout)
        rootLayout->addWidget(overlayTopRight, 0, 0, Qt::AlignTop | Qt::AlignRight);
    overlayTopRight->raise();

    updateOverlayMargins();

    buttonOverlayRoot = new QWidget(overlayTopRight);
    overlayTopRightLayout->addWidget(buttonOverlayRoot);
    buttonOverlayRoot->setAttribute(Qt::WA_StyledBackground, false);

    container = new ButtonContainerWidget(buttonOverlayRoot);
    container->show();
    container->raise();

    collapseButton = new QPushButton(buttonOverlayRoot);
    expandButton = new QPushButton(buttonOverlayRoot);

    constexpr int toggleSize = 24;
    const QColor iconColor(70, 70, 70, 220);

    collapseButton->setFixedSize(toggleSize, toggleSize);
    expandButton->setFixedSize(toggleSize, toggleSize);

    collapseButton->setIcon(createArrowIcon(iconColor, true));
    expandButton->setIcon(createArrowIcon(iconColor, false));
    collapseButton->setIconSize(QSize(14, 14));
    expandButton->setIconSize(QSize(14, 14));

    const QString toggleStyle = QStringLiteral(
        "QPushButton {"
        "  background-color: rgba(255,255,255,56);"
        "  border: none;"
        "  padding: 0px;"
        "  border-radius: 12px;"
        "}"
        "QPushButton:hover {"
        "  background-color: rgba(255,255,255,88);"
        "}"
    );
    collapseButton->setStyleSheet(toggleStyle);
    expandButton->setStyleSheet(toggleStyle);

    {
        const int r = collapseButton->width() / 2;
        buttonOverlayRoot->setFixedSize(container->width(), r + container->height() + r);
    }

    updateButtonOverlayGeometry();

    connect(collapseButton, &QPushButton::clicked, this, [this]() { setButtonOverlayCollapsed(true, true); });
    connect(expandButton, &QPushButton::clicked, this, [this]() { setButtonOverlayCollapsed(false, true); });

    if (auto* screen = QGuiApplication::primaryScreen())
    {
        connect(screen, &QScreen::geometryChanged, desktopRoot, [this](const QRect&)
        {
            refreshOverlayForScreen();
        });
    }
}

ButtonContainerWidget* ButtonOverlayController::buttonContainer() const
{
    return container;
}

bool ButtonOverlayController::isAnimating() const
{
    return animating;
}

void ButtonOverlayController::raiseAll()
{
    if (container)
        container->raise();
    if (collapseButton)
        collapseButton->raise();
    if (expandButton)
        expandButton->raise();
}

void ButtonOverlayController::refreshOverlayForScreen()
{
    updateOverlayMargins();
    updateButtonOverlayGeometry();
}

void ButtonOverlayController::updateOverlayMargins()
{
    if (animating)
        return;

    int desktopWidth = 0;
    if (auto* screen = QGuiApplication::primaryScreen())
        desktopWidth = screen->geometry().width();
    bleedRight = Win32Helper::recommendedRightBleed(desktopWidth);

    if (overlayTopRightLayout)
        overlayTopRightLayout->setContentsMargins(overlayPadding, topAlignedWhenCollapsed ? 0 : overlayPadding, overlayPadding + bleedRight, overlayPadding);
}

void ButtonOverlayController::updateButtonOverlayGeometry()
{
    if (!desktopRoot || !buttonOverlayRoot || !container || !collapseButton || !expandButton)
        return;
    if (animating)
        return;

    const int toggleSize = collapseButton->width();
    const int r = toggleSize / 2;
    const int topPad = r;

    const int w = container->width();
    const int h = container->height();

    const QPoint containerExpandedPos(0, topPad);
    const QPoint containerCollapsedPos(0, -h - topPad - 2);

    const int toggleX = (w - toggleSize) / 2;
    const QPoint expandVisiblePos((w / 2) - r, -r);
    const QPoint expandHiddenPos((w / 2) - r, -toggleSize);

    container->move(collapsed ? containerCollapsedPos : containerExpandedPos);
    collapseButton->move(toggleX, container->y() + h - r);
    collapseButton->setVisible(!collapsed);

    expandButton->move(collapsed ? expandVisiblePos : expandHiddenPos);
    expandButton->setVisible(collapsed);

    container->setEnabled(!collapsed);
    collapseButton->setEnabled(!collapsed);
    expandButton->setEnabled(collapsed);
}

void ButtonOverlayController::setButtonOverlayCollapsed(bool collapse, bool animated)
{
    if (!desktopRoot || !buttonOverlayRoot || !container || !collapseButton || !expandButton)
        return;
    if (animating)
        return;
    if (collapsed == collapse)
        return;

    int deltaY = 0;
    if (overlayTopRightLayout)
    {
        const int oldTop = overlayTopRightLayout->contentsMargins().top();
        topAlignedWhenCollapsed = collapse;
        updateOverlayMargins();
        const int newTop = overlayTopRightLayout->contentsMargins().top();
        deltaY = oldTop - newTop;
    }
    else
    {
        topAlignedWhenCollapsed = collapse;
    }

    if (deltaY != 0)
    {
        container->move(container->x(), container->y() + deltaY);
        if (collapse)
            collapseButton->move(collapseButton->x(), collapseButton->y() + deltaY);
        else
            expandButton->move(expandButton->x(), expandButton->y() + deltaY);
    }

    if (collapse)
    {
        collapseButton->setVisible(true);
        expandButton->setVisible(false);
    }
    else
    {
        collapseButton->setVisible(false);
        expandButton->setVisible(true);
    }

    const QPoint containerFrom = container->pos();
    const QPoint collapseFrom = collapseButton->pos();
    const QPoint expandFrom = expandButton->pos();
    const QPoint containerGlobal0 = container->mapToGlobal(QPoint(0, 0));
    const QPoint overlayGlobal0 = buttonOverlayRoot->mapToGlobal(QPoint(0, 0));
    const QPoint expandGlobal0 = expandButton->mapToGlobal(QPoint(0, 0));

    const int toggleSize = collapseButton->width();
    const int r = toggleSize / 2;
    const int topPad = r;
    const int w = container->width();
    const int h = container->height();

    const QPoint containerExpandedPos(0, topPad);
    const QPoint containerCollapsedPos(0, -h - topPad - 2);
    const QPoint containerTo = collapse ? containerCollapsedPos : containerExpandedPos;

    const int toggleX = (w - toggleSize) / 2;
    const QPoint collapseTo(toggleX, containerTo.y() + h - r);
    const QPoint expandVisiblePos((w / 2) - r, -r);
    const QPoint expandHiddenPos((w / 2) - r, -toggleSize);

    if (!animated)
    {
        collapsed = collapse;
        updateButtonOverlayGeometry();
        return;
    }

    animating = true;
    container->setEnabled(false);
    collapseButton->setEnabled(false);
    expandButton->setEnabled(false);

    auto* group = new QParallelAnimationGroup(this);

    auto* containerPosAnim = new QPropertyAnimation(container, "pos", group);
    containerPosAnim->setDuration(320);
    containerPosAnim->setStartValue(containerFrom);
    containerPosAnim->setEndValue(containerTo);
    containerPosAnim->setEasingCurve(QEasingCurve::InOutSine);
    group->addAnimation(containerPosAnim);

    connect(containerPosAnim, &QVariantAnimation::valueChanged, this, [this, toggleX, h, r](const QVariant&)
    {
        collapseButton->move(toggleX, container->y() + h - r);
    });


    auto* expandPosAnim = new QPropertyAnimation(expandButton, "pos", group);
    expandPosAnim->setDuration(320);
    expandPosAnim->setStartValue(expandFrom);
    expandPosAnim->setEndValue(collapse ? expandVisiblePos : expandHiddenPos);
    expandPosAnim->setEasingCurve(QEasingCurve::InOutSine);
    group->addAnimation(expandPosAnim);


    connect(group, &QParallelAnimationGroup::finished, this, [this, collapse]()
    {
        collapsed = collapse;
        animating = false;
        updateButtonOverlayGeometry();

        raiseAll();
    });

    group->start(QAbstractAnimation::DeleteWhenStopped);
}
