#pragma once

#include "Models/DockContainer.h"
#include "Models/LaunchItem.h"
#include <QObject>
#include <QRect>
#include <QVector>

class ConfigurationMaskWidget;
class ConfigurationWindowDialog;
class QWidget;

class ConfigurationService : public QObject
{
    Q_OBJECT

public:
    explicit ConfigurationService(QWidget* surface, QObject* parent = nullptr);

    bool isConfiguring() const;

    void beginConfiguration(
        const Models::DockContainer& draftContainer,
        const QRect& containerRectInSurface,
        const QVector<Models::LaunchItem>& baseItems = {},
        bool allowLaunchItems = true);
    void updateContainerRect(const QRect& containerRectInSurface);
    void updateDraftGeometry(const QRect& containerRectInSurface);
    void endConfiguration();

    Models::DockContainer currentDraft() const;
    void warmupDiscoveryAsync();
    void resetDiscoveryCache();

signals:
    void configurationCompleted(const Models::DockContainer& container, const QVector<Models::LaunchItem>& pendingLaunchItems);
    void configurationCancelled();
    void previewLaunchItemsChanged(const QUuid& containerId, const QVector<Models::LaunchItem>& items);

private:
    void showMaskAndWindow();
    void hideMaskAndWindow();
    void repositionWindow();

    QWidget* surface;
    ConfigurationMaskWidget* mask;
    ConfigurationWindowDialog* window;

    bool configuring = false;
    Models::DockContainer draft;
    QRect containerRect;
    QVector<Models::LaunchItem> baseLaunchItems;
    bool transitioning = false;
};
