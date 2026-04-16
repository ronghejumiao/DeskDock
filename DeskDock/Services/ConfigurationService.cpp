#include "Services/ConfigurationService.h"
#include "Controls/ConfigurationMaskWidget.h"
#include "Controls/ConfigurationWindowDialog.h"
#include "Services/WindowPositionService.h"

#include <QParallelAnimationGroup>
#include <QPropertyAnimation>
#include <QGuiApplication>
#include <QScreen>

ConfigurationService::ConfigurationService(QWidget* surface, QObject* parent)
    : QObject(parent)
    , surface(surface)
    , mask(new ConfigurationMaskWidget(surface))
    , window(new ConfigurationWindowDialog(nullptr))
{
    mask->hide();

    connect(mask, &ConfigurationMaskWidget::maskClicked, this, [this]()
    {
        if (!configuring)
            return;
        emit configurationCancelled();
        endConfiguration();
    });

    connect(window, &ConfigurationWindowDialog::configurationCancelled, this, [this]()
    {
        if (!configuring)
            return;
        emit configurationCancelled();
        endConfiguration();
    });

    connect(window, &ConfigurationWindowDialog::configurationSaved, this, [this]()
    {
        if (!configuring)
            return;
        Models::DockContainer result = draft;
        window->applyToContainer(result);
        emit configurationCompleted(result, window->pendingLaunchItems());
        endConfiguration();
    });

    connect(window, &ConfigurationWindowDialog::previewLaunchItemsChanged, this, [this](const QVector<Models::LaunchItem>& items)
    {
        if (!configuring)
            return;
        emit previewLaunchItemsChanged(draft.id, items);
    });

    connect(window, &ConfigurationWindowDialog::dialogHidden, this, [this]()
    {
        if (!configuring || transitioning)
            return;
        emit configurationCancelled();
        endConfiguration();
    });
}

bool ConfigurationService::isConfiguring() const
{
    return configuring;
}

Models::DockContainer ConfigurationService::currentDraft() const
{
    return draft;
}

void ConfigurationService::warmupDiscoveryAsync()
{
    if (window)
        window->warmupDiscoveryAsync();
}

void ConfigurationService::resetDiscoveryCache()
{
    if (window)
        window->resetDiscoveryCache();
}

void ConfigurationService::beginConfiguration(
    const Models::DockContainer& draftContainer,
    const QRect& containerRectInSurface,
    const QVector<Models::LaunchItem>& baseItems,
    bool allowLaunchItems)
{
    if (configuring)
        endConfiguration();

    draft = draftContainer;
    containerRect = containerRectInSurface;
    draft.positionX = containerRect.x();
    draft.positionY = containerRect.y();
    draft.width = containerRect.width();
    draft.height = containerRect.height();
    configuring = true;
    baseLaunchItems = baseItems;
    window->setFromContainer(draft);
    window->setLauncherSectionVisible(allowLaunchItems);
    window->setExistingLaunchItems(baseLaunchItems);
    window->clearPendingLaunchItems();
    showMaskAndWindow();
}

void ConfigurationService::updateContainerRect(const QRect& containerRectInSurface)
{
    if (!configuring)
        return;
    containerRect = containerRectInSurface;
    repositionWindow();
    mask->setContainerRect(containerRect);
}

void ConfigurationService::updateDraftGeometry(const QRect& containerRectInSurface)
{
    if (!configuring)
        return;
    containerRect = containerRectInSurface;
    draft.positionX = containerRect.x();
    draft.positionY = containerRect.y();
    draft.width = containerRect.width();
    draft.height = containerRect.height();
    repositionWindow();
    mask->setContainerRect(containerRect);
}

void ConfigurationService::endConfiguration()
{
    const bool wasConfiguring = configuring;
    if (window)
    configuring = false;
    if (wasConfiguring && window)
        window->dismissTransientWindows();
    hideMaskAndWindow();
}

void ConfigurationService::showMaskAndWindow()
{
    mask->setGeometry(surface->rect());
    mask->setContainerRect(containerRect);
    mask->setOverlayOpacity(0.0);
    mask->show();
    mask->raise();

    repositionWindow();
    window->setWindowOpacity(0.0);
    window->show();
    window->raise();

    transitioning = true;

    const QRect finalGeom(window->pos(), window->size());
    QRect startGeom = finalGeom;
    startGeom.setSize(QSize(qRound(finalGeom.width() * 0.96), qRound(finalGeom.height() * 0.96)));
    startGeom.moveCenter(finalGeom.center() + QPoint(0, 10));
    window->setGeometry(startGeom);

    auto* group = new QParallelAnimationGroup(this);

    auto* maskOpacityAnim = new QPropertyAnimation(mask, "overlayOpacity", group);
    maskOpacityAnim->setDuration(220);
    maskOpacityAnim->setStartValue(0.0);
    maskOpacityAnim->setEndValue(1.0);
    maskOpacityAnim->setEasingCurve(QEasingCurve::OutCubic);
    group->addAnimation(maskOpacityAnim);

    auto* winOpacityAnim = new QPropertyAnimation(window, "windowOpacity", group);
    winOpacityAnim->setDuration(220);
    winOpacityAnim->setStartValue(0.0);
    winOpacityAnim->setEndValue(1.0);
    winOpacityAnim->setEasingCurve(QEasingCurve::OutCubic);
    group->addAnimation(winOpacityAnim);

    auto* winGeomAnim = new QPropertyAnimation(window, "geometry", group);
    winGeomAnim->setDuration(260);
    winGeomAnim->setStartValue(startGeom);
    winGeomAnim->setEndValue(finalGeom);
    winGeomAnim->setEasingCurve(QEasingCurve::OutCubic);
    group->addAnimation(winGeomAnim);

    connect(group, &QParallelAnimationGroup::finished, this, [this]()
    {
        transitioning = false;
    });

    group->start(QAbstractAnimation::DeleteWhenStopped);
}

void ConfigurationService::hideMaskAndWindow()
{
    if (!mask || !window)
        return;

    if (!mask->isVisible() && !window->isVisible())
        return;

    if (transitioning)
        return;

    transitioning = true;

    const QRect startGeom(window->pos(), window->size());
    QRect endGeom = startGeom;
    endGeom.setSize(QSize(qRound(startGeom.width() * 0.96), qRound(startGeom.height() * 0.96)));
    endGeom.moveCenter(startGeom.center() + QPoint(0, 8));

    auto* group = new QParallelAnimationGroup(this);

    auto* maskOpacityAnim = new QPropertyAnimation(mask, "overlayOpacity", group);
    maskOpacityAnim->setDuration(180);
    maskOpacityAnim->setStartValue(mask->overlayOpacity());
    maskOpacityAnim->setEndValue(0.0);
    maskOpacityAnim->setEasingCurve(QEasingCurve::InCubic);
    group->addAnimation(maskOpacityAnim);

    auto* winOpacityAnim = new QPropertyAnimation(window, "windowOpacity", group);
    winOpacityAnim->setDuration(180);
    winOpacityAnim->setStartValue(window->windowOpacity());
    winOpacityAnim->setEndValue(0.0);
    winOpacityAnim->setEasingCurve(QEasingCurve::InCubic);
    group->addAnimation(winOpacityAnim);

    auto* winGeomAnim = new QPropertyAnimation(window, "geometry", group);
    winGeomAnim->setDuration(180);
    winGeomAnim->setStartValue(startGeom);
    winGeomAnim->setEndValue(endGeom);
    winGeomAnim->setEasingCurve(QEasingCurve::InCubic);
    group->addAnimation(winGeomAnim);

    connect(group, &QParallelAnimationGroup::finished, this, [this]()
    {
        mask->hide();
        window->hide();
        mask->clearMask();
        mask->setContainerRect(QRect());
        transitioning = false;
    });

    group->start(QAbstractAnimation::DeleteWhenStopped);
}

void ConfigurationService::repositionWindow()
{
    if (!surface)
        return;

    QPoint surfaceTopLeft = surface->mapToGlobal(QPoint(0, 0));
    QRect containerGlobal(containerRect.topLeft() + surfaceTopLeft, containerRect.size());

    QScreen* screen = QGuiApplication::screenAt(containerGlobal.center());
    if (!screen)
        screen = QGuiApplication::primaryScreen();
    QRect bounds = screen ? screen->availableGeometry() : QRect(0, 0, 1920, 1080);

    QSize desiredSize = window->sizeHint().expandedTo(QSize(320, 200));
    window->resize(desiredSize);
    QPoint pos = WindowPositionService::calculateBestWindowPosition(containerGlobal, window->size(), bounds, 10);
    window->move(pos);
}
