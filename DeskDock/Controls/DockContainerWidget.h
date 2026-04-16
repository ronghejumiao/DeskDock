#pragma once

#include "Models/DockContainer.h"
#include "Models/LaunchItem.h"
#include <QHash>
#include <QPointer>
#include <QPixmap>
#include <QVector>
#include <QWidget>

class QEnterEvent;
class QVariantAnimation;
class QScrollBar;

class DockContainerWidget : public QWidget
{
    Q_OBJECT

public:
    explicit DockContainerWidget(QWidget* parent = nullptr);

    const Models::DockContainer& container() const;
    void setContainer(const Models::DockContainer& value);

    bool isEditMode() const;
    void setEditMode(bool value);

    void setLaunchItems(const QVector<Models::LaunchItem>& items, const QVector<QUuid>& containerItemIds = {});

    // Widget container mode: host an embedded widget instead of the LaunchItems grid.
    bool hasEmbeddedWidget() const;
    void setEmbeddedWidget(QWidget* widget);
    void setEmbeddedWidgetInteractionOverride(bool value);
    void setContextMenuSuppressed(bool value);
    bool isContextMenuSuppressed() const;

    void refreshDockHoverStaySetting();
    void refreshDisplaySettings();

    // Used by "move/copy" flow: force dock containers expanded and treat clicks as "pick this container".
    bool isForceExpanded() const;
    void setForceExpanded(bool value);
    bool isPickDestinationMode() const;
    void setPickDestinationMode(bool value);

    // Used by "add widget" flow: temporarily collapse dock containers (even in edit mode),
    // so the canvas is clearer while drawing/assembling a widget container.
    bool isForceDockCollapsed() const;
    void setForceDockCollapsed(bool value);

signals:
    void containerGeometryChanged(const QUuid& id, const QRect& rect);
    void containerInteractionFinished(const QUuid& id, const QRect& rect);
    void containerClicked(const QUuid& id);
    void editRequested(const QUuid& id);
    void deleteRequested(const QUuid& id);
    void launchItemDeleteRequested(const QUuid& containerId, const QUuid& containerItemId);
    void tempLaunchItemDismissRequested(const QUuid& containerId, const QString& filePath);
    void launchItemChooseCustomIconRequested(const QUuid& containerId, const QUuid& containerItemId, const QString& suggestedPath);
    void launchItemClearCustomIconRequested(const QUuid& containerId, const QUuid& containerItemId);
    void iconTransferRequested(const QUuid& sourceContainerId,
                               const QUuid& sourceContainerItemId,
                               const QUuid& launchItemId,
                               const QString& filePath,
                               const QString& arguments,
                               const QString& workingDirectory,
                               const QString& displayName,
                               bool copy);

    void launchItemsReordered(const QUuid& containerId, const QVector<QUuid>& containerItemIds);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;

private:
    enum class Hit
    {
        None,
        Move,
        TopLeft,
        TopRight,
        BottomLeft,
        BottomRight,
    };

    Hit hitTest(const QPoint& pos) const;
    QRect clampToParent(const QRect& r) const;
    void updateHoverCursor(const QPoint& localPos);
    void scheduleDockUpdate();
    void applyDockIfNeeded();
    void updateDockTargets();
    void animateTo(const QRect& target);
    QPixmap resolveItemIcon(const Models::LaunchItem& item, int size) const;
    void emitTransferRequest(int launchIndex, bool copy);
    void updateScrollBar();
    void layoutEmbeddedWidget();

    Models::DockContainer model;
    bool editMode = false;
    bool forceExpanded = false;
    bool pickDestinationMode = false;
    QVector<Models::LaunchItem> launchItems;
    QVector<QUuid> launchItemContainerIds;
    mutable QHash<QString, QPixmap> iconCache;
    int selectedLaunchIndex = -1;

    QScrollBar* vScrollBar = nullptr;
    int scrollOffsetY = 0;

    bool dragging = false;
    bool resizing = false;
    Hit activeHit = Hit::None;
    QPoint dragStart;
    QRect originalRect;

    // Icon reordering (edit mode): drag icons to rearrange within the container.
    bool iconDragging = false;
    bool iconReorderDirty = false;
    int iconDragIndex = -1;
    QUuid iconDragItemId;
    QPoint iconDragOffset; // local offset from mouse to the dragged cell's top-left
    QPointF iconDragCellPos; // local top-left for the dragged cell while dragging
    QHash<QUuid, QPointF> itemCellVisualPos;
    QHash<QUuid, QPointer<QVariantAnimation>> itemCellAnims;

    bool hoverInside = false;
    bool dockActive = false;
    bool dockCollapsed = false;
    bool forceDockCollapsed = false;
    bool hasGeomBeforeForceDockCollapse = false;
    QRect geomBeforeForceDockCollapse;
    QRect dockExpandedGeom;
    QRect dockCollapsedGeom;
    class QTimer* dockCollapseTimer = nullptr;
    class QPropertyAnimation* dockAnim = nullptr;

    bool contextMenuOpen = false;

    QWidget* embeddedWidget = nullptr;
    bool embeddedWidgetInteractionOverride = false;
    bool contextMenuSuppressed = false;
};
