#pragma once

#include "Models/DockContainer.h"
#include "Models/LaunchItem.h"
#include <QHash>
#include <QPixmap>
#include <QVector>
#include <QWidget>

class QEnterEvent;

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

    void refreshDockHoverStaySetting();
    void refreshDisplaySettings();

signals:
    void containerGeometryChanged(const QUuid& id, const QRect& rect);
    void containerInteractionFinished(const QUuid& id, const QRect& rect);
    void editRequested(const QUuid& id);
    void deleteRequested(const QUuid& id);
    void launchItemDeleteRequested(const QUuid& containerId, const QUuid& containerItemId);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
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

    Models::DockContainer model;
    bool editMode = false;
    QVector<Models::LaunchItem> launchItems;
    QVector<QUuid> launchItemContainerIds;
    mutable QHash<QString, QPixmap> iconCache;
    int selectedLaunchIndex = -1;

    bool dragging = false;
    bool resizing = false;
    Hit activeHit = Hit::None;
    QPoint dragStart;
    QRect originalRect;

    bool hoverInside = false;
    bool dockActive = false;
    bool dockCollapsed = false;
    QRect dockExpandedGeom;
    QRect dockCollapsedGeom;
    class QTimer* dockCollapseTimer = nullptr;
    class QPropertyAnimation* dockAnim = nullptr;
};
