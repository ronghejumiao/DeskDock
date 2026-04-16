#include "Controls/DockContainerWidget.h"
#include "Widgets/NowPlayingComposableWidget.h"
#include "Utils/IconDecodeHelper.h"
#include "Utils/Win32Helper.h"
#include <QFileIconProvider>
#include <QFileInfo>
#include <QContextMenuEvent>
#include <QCryptographicHash>
#include <QGuiApplication>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPointer>
#include <QScrollBar>
#include <QSet>
#include <QSettings>
#include <QStyle>
#include <QPropertyAnimation>
#include <QVariantAnimation>
#include <QWheelEvent>
#include <QResizeEvent>
#include <QSignalBlocker>
#include <QScreen>
#include <QTimer>
#include <QUrl>
#include <QCursor>
#include <cmath>

namespace
{
    constexpr int HandleSize = 10;
    constexpr int MinWidth = 80;
    constexpr int MinHeight = 60;
    constexpr int DefaultDockHoverStaySeconds = 2;
    constexpr int DefaultItemIconSize = 48;
    constexpr int MinItemIconSize = 24;
    constexpr int MaxItemIconSize = 64;
    constexpr int DockRevealPx = 14;
    constexpr int ItemHeaderBottom = 30;
    constexpr int ItemPadding = 8;
    constexpr int ItemDeleteButtonSize = 18;
    constexpr int ItemCellSize = 64;
    constexpr int ItemCellSizeWithLabel = 82;
    constexpr int ScrollBarWidthPx = 12;
    constexpr int ScrollBarRightPaddingPx = 2;

    struct GridLayout
    {
        QRect itemsArea;
        int cols = 1;
        int visibleRows = 1;
        int totalRows = 0;
        int totalHeightPx = 0;
        bool scrollable = false;
    };

    GridLayout computeGridLayout(const QSize& widgetSize, int itemCount, const QSize& cellSize)
    {
        GridLayout g;
        g.itemsArea = QRect(ItemPadding, ItemHeaderBottom,
                            widgetSize.width() - ItemPadding * 2,
                            widgetSize.height() - ItemHeaderBottom - ItemPadding);
        if (g.itemsArea.width() <= 0 || g.itemsArea.height() <= 0)
            return g;

        auto computeInto = [&](const QRect& area)
        {
            g.cols = qMax(1, area.width() / qMax(1, cellSize.width()));
            g.visibleRows = qMax(1, area.height() / qMax(1, cellSize.height()));
            g.totalRows = (itemCount <= 0) ? 0 : ((itemCount + g.cols - 1) / g.cols);
            g.totalHeightPx = g.totalRows * cellSize.height();
        };

        computeInto(g.itemsArea);
        g.scrollable = (g.totalHeightPx > g.itemsArea.height());
        if (g.scrollable)
        {
            QRect shrunk = g.itemsArea;
            shrunk.setWidth(qMax(1, shrunk.width() - ScrollBarWidthPx - ScrollBarRightPaddingPx));
            g.itemsArea = shrunk;
            computeInto(g.itemsArea);
            g.scrollable = (g.totalHeightPx > g.itemsArea.height());
        }
        return g;
    }

    int indexAtPos(const QPoint& pos, const GridLayout& g, int itemCount, const QSize& cellSize, int scrollOffsetY)
    {
        if (itemCount <= 0)
            return -1;
        if (g.itemsArea.isEmpty() || !g.itemsArea.contains(pos))
            return -1;

        const int x = pos.x();
        const int yVirtual = pos.y() + qMax(0, scrollOffsetY);

        const int col = (x - g.itemsArea.left()) / qMax(1, cellSize.width());
        const int row = (yVirtual - g.itemsArea.top()) / qMax(1, cellSize.height());
        const int index = row * g.cols + col;
        if (index < 0 || index >= itemCount)
            return -1;
        return index;
    }

    int clampedIndexForPos(const QPoint& pos, const GridLayout& g, int itemCount, const QSize& cellSize, int scrollOffsetY)
    {
        if (itemCount <= 0)
            return -1;
        if (g.itemsArea.isEmpty())
            return -1;

        const int x = qBound(g.itemsArea.left(), pos.x(), g.itemsArea.right() - 1);
        const int yVirtual = qBound(g.itemsArea.top(), pos.y() + qMax(0, scrollOffsetY),
                                    g.itemsArea.top() + qMax(1, g.totalHeightPx) - 1);

        const int col = (x - g.itemsArea.left()) / qMax(1, cellSize.width());
        const int row = (yVirtual - g.itemsArea.top()) / qMax(1, cellSize.height());
        const int index = row * g.cols + col;
        return qBound(0, index, itemCount - 1);
    }

    QRect cellRectForIndexWithScroll(int index, const GridLayout& g, int itemCount, const QSize& cellSize, int scrollOffsetY)
    {
        if (itemCount <= 0 || index < 0 || index >= itemCount || g.itemsArea.isEmpty())
            return QRect();

        const int row = index / g.cols;
        const int col = index % g.cols;
        const int x = g.itemsArea.left() + col * cellSize.width();
        const int y = g.itemsArea.top() + row * cellSize.height() - qMax(0, scrollOffsetY);
        return QRect(x, y, cellSize.width(), cellSize.height());
    }

    int dockHideDelayMsFromSettings()
    {
        QSettings settings(QStringLiteral("EdgeDock"), QStringLiteral("DeskDock"));
        bool ok = false;
        double seconds = settings.value(QStringLiteral("dock/hover_stay_seconds"), double(DefaultDockHoverStaySeconds)).toDouble(&ok);
        if (!ok)
            seconds = DefaultDockHoverStaySeconds;
        if (!std::isfinite(seconds))
            seconds = DefaultDockHoverStaySeconds;
        seconds = qBound(0.0, seconds, 3600.0);
        return qMax(0, qRound(seconds * 1000.0));
    }

    int itemIconSizeFromSettings()
    {
        QSettings settings(QStringLiteral("EdgeDock"), QStringLiteral("DeskDock"));
        bool ok = false;
        double size = settings.value(QStringLiteral("container/icon_size"), double(DefaultItemIconSize)).toDouble(&ok);
        if (!ok)
            size = DefaultItemIconSize;
        if (!std::isfinite(size))
            size = DefaultItemIconSize;
        size = qBound(double(MinItemIconSize), size, double(MaxItemIconSize));
        return qRound(size);
    }

    int iconSpacingXFromSettings()
    {
        QSettings settings(QStringLiteral("EdgeDock"), QStringLiteral("DeskDock"));
        bool ok = false;
        double v = settings.value(QStringLiteral("container/icon_spacing_x"), 0.0).toDouble(&ok);
        if (!ok || !std::isfinite(v))
            v = 0.0;
        v = qBound(0.0, v, 128.0);
        return qRound(v);
    }

    int iconSpacingYFromSettings()
    {
        QSettings settings(QStringLiteral("EdgeDock"), QStringLiteral("DeskDock"));
        bool ok = false;
        double v = settings.value(QStringLiteral("container/icon_spacing_y"), 0.0).toDouble(&ok);
        if (!ok || !std::isfinite(v))
            v = 0.0;
        v = qBound(0.0, v, 128.0);
        return qRound(v);
    }

    QSize itemCellSizeFor(bool showAnyLabels, int iconSize)
    {
        // Keep previous defaults when spacing is 0:
        // - DefaultItemIconSize(48) -> ItemCellSize(64) => baseExtra=16
        // - DefaultItemIconSize(48) -> ItemCellSizeWithLabel(82) => baseExtra=34
        const int baseCell = showAnyLabels ? ItemCellSizeWithLabel : ItemCellSize;
        const int baseExtra = qMax(0, baseCell - DefaultItemIconSize);
        const int sx = iconSpacingXFromSettings();
        const int sy = iconSpacingYFromSettings();

        const int w = qMax(iconSize + 8, iconSize + baseExtra + sx);
        const int h = qMax(iconSize + 8, iconSize + baseExtra + sy);
        return QSize(w, h);
    }

    QRect itemDeleteButtonRect(const QRect& cellRect)
    {
        return QRect(cellRect.right() - ItemDeleteButtonSize + 2,
                     cellRect.top() - 2,
                     ItemDeleteButtonSize,
                     ItemDeleteButtonSize);
    }

    QRect snappedExpandedGlobalRect(const QRect& currentGlobal, const QRect& bounds, Models::DockSide side)
    {
        QRect r = currentGlobal;
        switch (side)
        {
            case Models::DockSide::Left:
                r.moveLeft(bounds.left());
                break;
            case Models::DockSide::Right:
                r.moveLeft(bounds.right() - r.width() + 1);
                break;
            case Models::DockSide::Top:
                r.moveTop(bounds.top());
                break;
            case Models::DockSide::Bottom:
                r.moveTop(bounds.bottom() - r.height() + 1);
                break;
        }

        if (r.height() <= bounds.height())
        {
            if (r.top() < bounds.top())
                r.moveTop(bounds.top());
            if (r.bottom() > bounds.bottom())
                r.moveBottom(bounds.bottom());
        }
        if (r.width() <= bounds.width())
        {
            if (r.left() < bounds.left())
                r.moveLeft(bounds.left());
            if (r.right() > bounds.right())
                r.moveRight(bounds.right());
        }
        return r;
    }

    QRect collapsedGlobalRectFromExpanded(const QRect& expandedGlobal, const QRect& bounds, Models::DockSide side)
    {
        QRect r = expandedGlobal;
        switch (side)
        {
            case Models::DockSide::Left:
                r.moveLeft(bounds.left() - r.width() + DockRevealPx);
                break;
            case Models::DockSide::Right:
                r.moveLeft(bounds.right() - DockRevealPx + 1);
                break;
            case Models::DockSide::Top:
                r.moveTop(bounds.top() - r.height() + DockRevealPx);
                break;
            case Models::DockSide::Bottom:
                r.moveTop(bounds.bottom() - DockRevealPx + 1);
                break;
        }
        return r;
    }

    int launchIndexAt(const QPoint& pos, const QSize& widgetSize, int itemCount, const QSize& cellSize)
    {
        if (itemCount <= 0)
            return -1;

        QRect itemsArea(ItemPadding, ItemHeaderBottom,
                        widgetSize.width() - ItemPadding * 2,
                        widgetSize.height() - ItemHeaderBottom - ItemPadding);
        if (!itemsArea.contains(pos))
            return -1;

        const int cols = qMax(1, itemsArea.width() / qMax(1, cellSize.width()));
        const int maxRows = qMax(1, itemsArea.height() / qMax(1, cellSize.height()));
        const int maxCount = cols * maxRows;
        const int count = qMin(maxCount, itemCount);

        const int col = (pos.x() - itemsArea.left()) / qMax(1, cellSize.width());
        const int row = (pos.y() - itemsArea.top()) / qMax(1, cellSize.height());
        const int index = row * cols + col;
        if (index < 0 || index >= count)
            return -1;
        return index;
    }

    QRect cellRectForIndex(int index, const QSize& widgetSize, int itemCount, const QSize& cellSize)
    {
        if (itemCount <= 0 || index < 0)
            return QRect();

        QRect itemsArea(ItemPadding, ItemHeaderBottom,
                        widgetSize.width() - ItemPadding * 2,
                        widgetSize.height() - ItemHeaderBottom - ItemPadding);
        if (itemsArea.isEmpty())
            return QRect();

        const int cols = qMax(1, itemsArea.width() / qMax(1, cellSize.width()));
        const int maxRows = qMax(1, itemsArea.height() / qMax(1, cellSize.height()));
        const int maxCount = cols * maxRows;
        const int count = qMin(maxCount, itemCount);
        if (index >= count)
            return QRect();

        const int row = index / cols;
        const int col = index % cols;
        return QRect(itemsArea.left() + col * cellSize.width(),
                     itemsArea.top() + row * cellSize.height(),
                     cellSize.width(),
                     cellSize.height());
    }

    int clampedLaunchIndexFor(const QPoint& pos, const QSize& widgetSize, int itemCount, const QSize& cellSize)
    {
        if (itemCount <= 0)
            return -1;

        QRect itemsArea(ItemPadding, ItemHeaderBottom,
                        widgetSize.width() - ItemPadding * 2,
                        widgetSize.height() - ItemHeaderBottom - ItemPadding);
        if (itemsArea.isEmpty())
            return -1;

        const int cols = qMax(1, itemsArea.width() / qMax(1, cellSize.width()));
        const int maxRows = qMax(1, itemsArea.height() / qMax(1, cellSize.height()));
        const int maxCount = cols * maxRows;
        const int count = qMin(maxCount, itemCount);
        if (count <= 0)
            return -1;

        const int x = qBound(itemsArea.left(), pos.x(), itemsArea.right() - 1);
        const int y = qBound(itemsArea.top(), pos.y(), itemsArea.bottom() - 1);

        const int col = (x - itemsArea.left()) / qMax(1, cellSize.width());
        const int row = (y - itemsArea.top()) / qMax(1, cellSize.height());
        const int index = row * cols + col;
        return qBound(0, index, count - 1);
    }

    template <typename T>
    void moveVectorItem(QVector<T>& vec, int from, int to)
    {
        if (from == to || from < 0 || to < 0 || from >= vec.size() || to >= vec.size())
            return;
        const T v = vec[from];
        vec.removeAt(from);
        vec.insert(to, v);
    }

    bool isAppLaunchItem(const Models::LaunchItem& item)
    {
        const QString path = item.filePath.trimmed();
        if (!item.arguments.trimmed().isEmpty())
            return true;
        if (path.startsWith(QStringLiteral("shell:"), Qt::CaseInsensitive))
            return true;
        const bool isDrivePath = (path.size() >= 3 && path[1] == QLatin1Char(':') &&
            (path[2] == QLatin1Char('\\') || path[2] == QLatin1Char('/')));
        const bool isUncPath = path.startsWith(QStringLiteral("\\\\"));
        const bool isLocalPath = isDrivePath || isUncPath;
        if (!isLocalPath)
        {
            const QUrl url(path);
            if (url.isValid() && !url.isLocalFile() && !url.scheme().isEmpty())
                return true;
        }

        QFileInfo fi(path);
        if (fi.isDir())
            return false;
        const QString ext = fi.suffix().toLower();
        static const QSet<QString> appExts = {
            QStringLiteral("exe"),
            QStringLiteral("com"),
            QStringLiteral("bat"),
            QStringLiteral("cmd"),
            QStringLiteral("msi"),
            QStringLiteral("lnk"),
            QStringLiteral("url"),
            QStringLiteral("appref-ms")
        };
        return appExts.contains(ext);
    }

    QString displayNameForItem(const Models::LaunchItem& item)
    {
        const QString customName = item.name.trimmed();
        const bool isApp = isAppLaunchItem(item);
        if (isApp && !customName.isEmpty())
            return customName;
        if (!isApp && !customName.isEmpty() && customName.contains(QLatin1Char('.')))
            return customName;
        const QString path = item.filePath.trimmed();
        if (path.startsWith(QStringLiteral("shell:"), Qt::CaseInsensitive))
            return path;
        QFileInfo fi(path);
        if (fi.isDir())
            return fi.fileName();
        if (isApp)
            return fi.completeBaseName();
        return fi.fileName();
    }

}

DockContainerWidget::DockContainerWidget(QWidget* parent)
    : QWidget(parent)
{
    setMouseTracking(true);
    setAttribute(Qt::WA_TranslucentBackground, true);

    vScrollBar = new QScrollBar(Qt::Vertical, this);
    vScrollBar->hide();
    vScrollBar->setCursor(Qt::ArrowCursor);
    vScrollBar->setStyleSheet(QStringLiteral(
        "QScrollBar:vertical{"
        "  background: transparent;"
        "  width: 12px;"
        "  margin: 0px;"
        "}"
        "QScrollBar::handle:vertical{"
        "  background: rgba(255,255,255,120);"
        "  border: 1px solid rgba(0,0,0,40);"
        "  border-radius: 5px;"
        "  min-height: 32px;"
        "  margin: 2px 3px 2px 3px;"
        "}"
        "QScrollBar::handle:vertical:hover{"
        "  background: rgba(255,255,255,160);"
        "  border: 1px solid rgba(0,0,0,55);"
        "}"
        "QScrollBar::handle:vertical:pressed{"
        "  background: rgba(255,255,255,190);"
        "  border: 1px solid rgba(0,0,0,70);"
        "}"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical{"
        "  height: 0px;"
        "  width: 0px;"
        "}"
        "QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical{"
        "  background: transparent;"
        "}"
    ));
    connect(vScrollBar, &QScrollBar::valueChanged, this, [this](int v)
    {
        scrollOffsetY = qMax(0, v);
        update();
    });

    dockCollapseTimer = new QTimer(this);
    dockCollapseTimer->setSingleShot(true);
    dockCollapseTimer->setInterval(dockHideDelayMsFromSettings());
    connect(dockCollapseTimer, &QTimer::timeout, this, [this]()
    {
        if (!dockActive || editMode || hoverInside || contextMenuOpen)
            return;
        if (!dockCollapsed)
        {
            dockCollapsed = true;
            animateTo(dockCollapsedGeom);
        }
    });
}

bool DockContainerWidget::isForceExpanded() const
{
    return forceExpanded;
}

void DockContainerWidget::setForceExpanded(bool value)
{
    if (forceExpanded == value)
        return;
    forceExpanded = value;

    if (!forceExpanded)
    {
        scheduleDockUpdate();
        return;
    }

    if (dockCollapseTimer)
        dockCollapseTimer->stop();

    if (dockActive && dockCollapsed)
    {
        dockCollapsed = false;
        updateDockTargets();
        animateTo(dockExpandedGeom);
    }
    raise();
}

bool DockContainerWidget::isForceDockCollapsed() const
{
    return forceDockCollapsed;
}

void DockContainerWidget::setForceDockCollapsed(bool value)
{
    if (forceDockCollapsed == value)
        return;
    forceDockCollapsed = value;

    if (forceDockCollapsed)
    {
        if (!hasGeomBeforeForceDockCollapse)
        {
            hasGeomBeforeForceDockCollapse = true;
            geomBeforeForceDockCollapse = geometry();
        }

        if (dockCollapseTimer)
            dockCollapseTimer->stop();

        if (model.mode == Models::ContainerMode::Dock && model.dockSide.has_value())
        {
            updateDockTargets();
            dockActive = true;
            dockCollapsed = true;
            animateTo(dockCollapsedGeom);
            raise();
        }
        return;
    }

    // Restore.
    if (editMode)
    {
        if (hasGeomBeforeForceDockCollapse)
            animateTo(geomBeforeForceDockCollapse);
    }
    else
    {
        scheduleDockUpdate();
    }

    hasGeomBeforeForceDockCollapse = false;
    geomBeforeForceDockCollapse = QRect();
}

bool DockContainerWidget::isPickDestinationMode() const
{
    return pickDestinationMode;
}

void DockContainerWidget::setPickDestinationMode(bool value)
{
    if (pickDestinationMode == value)
        return;
    pickDestinationMode = value;
    setForceExpanded(pickDestinationMode);
}

void DockContainerWidget::refreshDockHoverStaySetting()
{
    if (!dockCollapseTimer)
        return;

    dockCollapseTimer->setInterval(dockHideDelayMsFromSettings());

    if (dockActive && !editMode && !hoverInside && dockCollapseTimer->isActive())
    {
        dockCollapseTimer->stop();
        dockCollapseTimer->start();
    }
}

void DockContainerWidget::refreshDisplaySettings()
{
    iconCache.clear();
    updateScrollBar();
}

const Models::DockContainer& DockContainerWidget::container() const
{
    return model;
}

void DockContainerWidget::setContainer(const Models::DockContainer& value)
{
    model = value;
    updateScrollBar();
    update();
    scheduleDockUpdate();
}

void DockContainerWidget::setLaunchItems(const QVector<Models::LaunchItem>& items, const QVector<QUuid>& containerItemIds)
{
    if (embeddedWidget)
        return;
    launchItems = items;
    launchItemContainerIds = containerItemIds;
    if (launchItemContainerIds.size() != launchItems.size())
        launchItemContainerIds.clear();
    if (selectedLaunchIndex >= launchItems.size())
        selectedLaunchIndex = -1;
    // Launch item icon sources may change (custom icon, move/copy, discovery refresh). Clear cache so UI updates immediately.
    iconCache.clear();

    // Cancel any in-progress reorder animations/state.
    iconDragging = false;
    iconReorderDirty = false;
    iconDragIndex = -1;
    iconDragItemId = QUuid();
    itemCellVisualPos.clear();
    for (const auto& a : itemCellAnims)
    {
        if (a)
            a->stop();
    }
    itemCellAnims.clear();
    updateScrollBar();
    update();
}

bool DockContainerWidget::hasEmbeddedWidget() const
{
    return embeddedWidget != nullptr;
}

void DockContainerWidget::setEmbeddedWidget(QWidget* widget)
{
    if (embeddedWidget == widget)
        return;

    if (embeddedWidget)
    {
        embeddedWidget->hide();
        embeddedWidget->deleteLater();
        embeddedWidget = nullptr;
    }

    embeddedWidget = widget;
    if (embeddedWidget)
    {
        embeddedWidget->setParent(this);
        embeddedWidget->setAttribute(Qt::WA_StyledBackground, true);
        embeddedWidget->setStyleSheet("background: transparent;");
        embeddedWidget->setProperty("deskdock_render_card", false);
        embeddedWidget->setEnabled(!(editMode && !embeddedWidgetInteractionOverride));
        // In edit mode, containers must receive drag/resize/right-click. Make the embedded widget (and all its children)
        // click-through so events land on the container widget, not on internal controls.
        const bool transparent = editMode && !embeddedWidgetInteractionOverride;
        embeddedWidget->setAttribute(Qt::WA_TransparentForMouseEvents, transparent);
        for (auto* child : embeddedWidget->findChildren<QWidget*>(QString(), Qt::FindChildrenRecursively))
            child->setAttribute(Qt::WA_TransparentForMouseEvents, transparent);
        embeddedWidget->show();
        vScrollBar->hide();
        scrollOffsetY = 0;
        layoutEmbeddedWidget();
    }

    update();
}

void DockContainerWidget::layoutEmbeddedWidget()
{
    if (!embeddedWidget)
        return;
    const int margin = 10;
    embeddedWidget->setGeometry(rect().adjusted(margin, margin, -margin, -margin));
}

bool DockContainerWidget::isEditMode() const
{
    return editMode;
}

void DockContainerWidget::setEditMode(bool value)
{
    if (editMode == value)
        return;
    editMode = value;
    if (embeddedWidget)
    {
        embeddedWidget->setEnabled(!(editMode && !embeddedWidgetInteractionOverride));
        const bool transparent = editMode && !embeddedWidgetInteractionOverride;
        embeddedWidget->setAttribute(Qt::WA_TransparentForMouseEvents, transparent);
        for (auto* child : embeddedWidget->findChildren<QWidget*>(QString(), Qt::FindChildrenRecursively))
            child->setAttribute(Qt::WA_TransparentForMouseEvents, transparent);
    }
    update();
    if (editMode)
    {
        dockCollapseTimer->stop();
        if (dockActive && dockCollapsed)
        {
            dockCollapsed = false;
            setGeometry(dockExpandedGeom);
        }
    }
    else
    {
        // Leaving edit mode: cancel any in-progress icon drag/reorder animations.
        iconDragging = false;
        iconReorderDirty = false;
        iconDragIndex = -1;
        iconDragItemId = QUuid();
        itemCellVisualPos.clear();
        for (const auto& a : itemCellAnims)
        {
            if (a)
                a->stop();
        }
        itemCellAnims.clear();
        unsetCursor();
        scheduleDockUpdate();
    }
}

void DockContainerWidget::setEmbeddedWidgetInteractionOverride(bool value)
{
    if (embeddedWidgetInteractionOverride == value)
        return;
    embeddedWidgetInteractionOverride = value;
    if (!embeddedWidget)
        return;
    embeddedWidget->setEnabled(!(editMode && !embeddedWidgetInteractionOverride));
    const bool transparent = editMode && !embeddedWidgetInteractionOverride;
    embeddedWidget->setAttribute(Qt::WA_TransparentForMouseEvents, transparent);
    for (auto* child : embeddedWidget->findChildren<QWidget*>(QString(), Qt::FindChildrenRecursively))
        child->setAttribute(Qt::WA_TransparentForMouseEvents, transparent);
}

void DockContainerWidget::setContextMenuSuppressed(bool value)
{
    contextMenuSuppressed = value;
}

bool DockContainerWidget::isContextMenuSuppressed() const
{
    return contextMenuSuppressed;
}

void DockContainerWidget::paintEvent(QPaintEvent*)
{
    updateScrollBar();

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    QRectF r = rect().adjusted(1, 1, -1, -1);
    const double op = qBound(0.05, model.opacity, 1.0);
    QColor fill(255, 255, 255, qBound(0, int(qRound(64 * op)), 255));
    QColor border(255, 255, 255, qBound(0, int(qRound(128 * op)), 255));

    p.setBrush(fill);
    QPen pen(border, 1);
    if (editMode)
        pen.setStyle(Qt::DashLine);
    p.setPen(pen);
    p.drawRoundedRect(r, 10, 10);

    if (!embeddedWidget)
    {
        p.setPen(QColor(255, 255, 255, qBound(0, int(qRound(220 * op)), 255)));
        QString title = model.name.isEmpty() ? QStringLiteral("容器") : model.name;
        p.drawText(QRect(10, 6, width() - 20, 20), Qt::AlignLeft | Qt::AlignVCenter, title);
    }

    const int headerBottom = ItemHeaderBottom;
    const int padding = ItemPadding;

    QSettings settings(QStringLiteral("EdgeDock"), QStringLiteral("DeskDock"));
    const bool showFileNames = settings.value(QStringLiteral("display/show_file_name"), true).toBool();
    const bool showAppNames = settings.value(QStringLiteral("display/show_app_name"), false).toBool();
    const bool reserveLabelSpace = true;
    const int iconSize = itemIconSizeFromSettings();
    const QSize cell = itemCellSizeFor(reserveLabelSpace, iconSize);

    const GridLayout grid = computeGridLayout(size(), embeddedWidget ? 0 : launchItems.size(), cell);
    const QRect itemsArea = grid.itemsArea;
    if (!embeddedWidget && !itemsArea.isEmpty() && !launchItems.isEmpty())
    {
        const int cols = qMax(1, grid.cols);
        const int itemCount = launchItems.size();

        const int scroll = qBound(0, scrollOffsetY, qMax(0, grid.totalHeightPx - itemsArea.height()));
        const int firstRow = qMax(0, scroll / qMax(1, cell.height()));
        const int lastRow = qMax(firstRow, (scroll + itemsArea.height()) / qMax(1, cell.height()));
        const int startIndex = qBound(0, firstRow * cols, itemCount);
        const int endIndex = qBound(0, (lastRow + 2) * cols, itemCount); // +2 for partial row / animation slack

        const bool useAnimatedCells = iconDragging && (launchItems.size() == launchItemContainerIds.size());

        auto drawItemAt = [&](int i, QRect cellRect, bool isDraggingCell)
        {
            const auto& item = launchItems[i];
            const bool isApp = isAppLaunchItem(item);
            const bool showName = isApp ? showAppNames : showFileNames;
            QRect textRect;
            if (reserveLabelSpace)
                textRect = QRect(cellRect.left() + 4, cellRect.bottom() - 20, cellRect.width() - 8, 16);

            if (isDraggingCell)
            {
                // Subtle lifted backdrop.
                p.save();
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(255, 255, 255, 26));
                QRectF bg = cellRect.adjusted(4, 4, -4, -4);
                p.drawRoundedRect(bg, 14, 14);
                p.restore();
            }

            if (i == selectedLaunchIndex && !editMode)
            {
                QColor sel(59, 130, 246, 40);
                QColor selBorder(59, 130, 246, 120);
                QRectF selRect = cellRect.adjusted(4, 4, -4, -4);
                p.setBrush(sel);
                p.setPen(QPen(selBorder, 1));
                p.drawRoundedRect(selRect, 12, 12);
            }

            QPixmap pix = resolveItemIcon(item, iconSize);
            if (!pix.isNull())
            {
                int iconX = cellRect.left() + (cellRect.width() - iconSize) / 2;
                int iconY = cellRect.top() + (cellRect.height() - iconSize) / 2;
                if (reserveLabelSpace)
                {
                    const int iconTop = cellRect.top() + 6;
                    const int maxIconBottom = textRect.top() - 4;
                    iconY = qMin(iconTop, maxIconBottom - iconSize);
                }

                // Keep original aspect ratio (thumbnails can be non-square). Fit it into the square slot.
                QRect target(QPoint(iconX, iconY), QSize(iconSize, iconSize));
                const QSizeF content = pix.deviceIndependentSize();
                if (content.isValid() && content.width() > 0 && content.height() > 0)
                {
                    const qreal boundRatio = qreal(target.width()) / qreal(target.height());
                    const qreal contentRatio = content.width() / content.height();

                    if (!qFuzzyCompare(boundRatio, contentRatio))
                    {
                        int w = target.width();
                        int h = target.height();
                        if (contentRatio > boundRatio)
                        {
                            // Wider than slot: match width.
                            h = qMax(1, int(qRound(qreal(w) / contentRatio)));
                        }
                        else
                        {
                            // Taller than slot: match height.
                            w = qMax(1, int(qRound(qreal(h) * contentRatio)));
                        }
                        const int x = target.left() + (target.width() - w) / 2;
                        const int y = target.top() + (target.height() - h) / 2;
                        target = QRect(x, y, w, h);
                    }
                }

                p.drawPixmap(target, pix);
            }

            if (showName)
            {
                QFont f = p.font();
                f.setPointSize(8);
                p.setFont(f);
                p.setPen(QColor(255, 255, 255, 220));
                QFontMetrics fm(f);
                const QString name = displayNameForItem(item);
                const QString elided = fm.elidedText(name, Qt::ElideRight, textRect.width());
                p.drawText(textRect, Qt::AlignHCenter | Qt::AlignVCenter, elided);
            }

            if (editMode && i < launchItemContainerIds.size() && !(useAnimatedCells && item.id == iconDragItemId))
            {
                const QRect deleteRect = itemDeleteButtonRect(cellRect);
                p.setBrush(QColor(239, 68, 68, 220));
                p.setPen(Qt::NoPen);
                p.drawEllipse(deleteRect);

                p.setRenderHint(QPainter::Antialiasing, false);
                p.setPen(QPen(Qt::white, 2));
                const int inset = 5;
                p.drawLine(deleteRect.left() + inset, deleteRect.top() + inset,
                           deleteRect.right() - inset, deleteRect.bottom() - inset);
                p.drawLine(deleteRect.right() - inset, deleteRect.top() + inset,
                           deleteRect.left() + inset, deleteRect.bottom() - inset);
                p.setRenderHint(QPainter::Antialiasing, true);
            }
        };

        for (int i = startIndex; i < endIndex; ++i)
        {
            const auto& item = launchItems[i];
            if (useAnimatedCells && item.id == iconDragItemId)
                continue;

            QRect cellRect = cellRectForIndexWithScroll(i, grid, itemCount, cell, scroll);
            if (cellRect.isNull())
                continue;
            if (!itemsArea.intersects(cellRect))
                continue;
            if (useAnimatedCells && itemCellVisualPos.contains(item.id))
                cellRect.moveTopLeft(itemCellVisualPos.value(item.id).toPoint());
            drawItemAt(i, cellRect, false);
        }

        if (useAnimatedCells && !iconDragItemId.isNull())
        {
            const int i = iconDragIndex;
            if (i >= 0 && i < itemCount && launchItems[i].id == iconDragItemId)
            {
                QRect cellRect(iconDragCellPos.toPoint(), cell);
                p.save();
                const QPointF c = cellRect.center();
                p.translate(c);
                p.scale(1.08, 1.08);
                p.translate(-c);

                p.setPen(Qt::NoPen);
                p.setBrush(QColor(0, 0, 0, 28));
                QRectF shadow = cellRect.adjusted(8, 10, -8, -6);
                p.drawRoundedRect(shadow, 16, 16);

                drawItemAt(i, cellRect, true);
                p.restore();
            }
        }
    }

    if (editMode)
    {
        // Resize handles: keep them visible on both dark and light wallpapers.
        p.setBrush(QColor(255, 255, 255, 240));
        p.setPen(QPen(QColor(37, 99, 235, 220), 1));

        QRect tl(0, 0, HandleSize, HandleSize);
        QRect tr(width() - HandleSize, 0, HandleSize, HandleSize);
        QRect bl(0, height() - HandleSize, HandleSize, HandleSize);
        QRect br(width() - HandleSize, height() - HandleSize, HandleSize, HandleSize);
        p.setBrush(QColor(0, 0, 0, 22));
        p.setPen(Qt::NoPen);
        p.drawEllipse(tl.translated(1, 1));
        p.drawEllipse(tr.translated(1, 1));
        p.drawEllipse(bl.translated(1, 1));
        p.drawEllipse(br.translated(1, 1));

        p.setBrush(QColor(255, 255, 255, 245));
        p.setPen(QPen(QColor(37, 99, 235, 220), 1));
        p.drawEllipse(tl);
        p.drawEllipse(tr);
        p.drawEllipse(bl);
        p.drawEllipse(br);
    }
}

void DockContainerWidget::wheelEvent(QWheelEvent* event)
{
    if (!vScrollBar || !vScrollBar->isVisible())
    {
        QWidget::wheelEvent(event);
        return;
    }

    const QPoint angle = event->angleDelta();
    const QPoint pixel = event->pixelDelta();
    const int deltaY = !pixel.isNull() ? pixel.y() : angle.y();
    if (deltaY == 0)
    {
        QWidget::wheelEvent(event);
        return;
    }

    if (!pixel.isNull())
    {
        // High precision / touchpad scrolling: pixelDelta is already in pixels.
        vScrollBar->setValue(vScrollBar->value() - deltaY);
    }
    else
    {
        // Typical wheel: angleDelta is +/-120 per notch. Scroll by one row per notch.
        const bool reserveLabelSpace = true;
        const int iconSize = itemIconSizeFromSettings();
        const QSize cell = itemCellSizeFor(reserveLabelSpace, iconSize);
        const int step = qMax(1, cell.height());
        const int notches = deltaY / 120;
        vScrollBar->setValue(vScrollBar->value() - notches * step);
    }
    event->accept();
}

void DockContainerWidget::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    updateScrollBar();
    if (embeddedWidget)
        layoutEmbeddedWidget();
}

void DockContainerWidget::updateScrollBar()
{
    if (!vScrollBar)
        return;
    if (embeddedWidget)
    {
        vScrollBar->hide();
        if (scrollOffsetY != 0)
            scrollOffsetY = 0;
        return;
    }

    const bool reserveLabelSpace = true;
    const int iconSize = itemIconSizeFromSettings();
    const QSize cell = itemCellSizeFor(reserveLabelSpace, iconSize);
    const GridLayout grid = computeGridLayout(size(), launchItems.size(), cell);

    const int maxScroll = qMax(0, grid.totalHeightPx - grid.itemsArea.height());
    if (maxScroll <= 0 || launchItems.isEmpty() || grid.itemsArea.isEmpty())
    {
        const bool wasVisible = vScrollBar->isVisible();
        vScrollBar->hide();
        if (scrollOffsetY != 0)
        {
            scrollOffsetY = 0;
            QSignalBlocker blocker(vScrollBar);
            vScrollBar->setValue(0);
        }
        if (wasVisible)
            update();
        return;
    }

    vScrollBar->show();
    vScrollBar->raise();

    const int x = width() - ItemPadding - ScrollBarWidthPx;
    const int y = ItemHeaderBottom;
    const int h = qMax(1, height() - ItemHeaderBottom - ItemPadding);
    vScrollBar->setGeometry(x, y, ScrollBarWidthPx, h);

    QSignalBlocker blocker(vScrollBar);
    vScrollBar->setRange(0, maxScroll);
    vScrollBar->setPageStep(qMax(1, grid.itemsArea.height()));
    vScrollBar->setSingleStep(qMax(1, cell.height()));
    vScrollBar->setValue(qBound(0, scrollOffsetY, maxScroll));
    scrollOffsetY = vScrollBar->value();
}

QPixmap DockContainerWidget::resolveItemIcon(const Models::LaunchItem& item, int size) const
{
    const qreal dpr = devicePixelRatioF();
    const int sizePx = qMax(1, qRound(size * dpr));
    QString key;
    QString source = item.iconPath.trimmed();
    if (source.isEmpty())
        source = item.filePath.trimmed();

    if (!item.iconData.isEmpty())
    {
        // Use embedded icon bytes first (e.g. Steam cached icon, UWP resolved icons).
        const QByteArray digest = QCryptographicHash::hash(item.iconData, QCryptographicHash::Sha1).toHex();
        const QString dataKey = QStringLiteral("data|") + QString::number(sizePx) + QStringLiteral("|") + QString::fromLatin1(digest);
        if (iconCache.contains(dataKey))
            return iconCache.value(dataKey);

        QPixmap pix;
        if (pix.loadFromData(item.iconData))
        {
            pix = pix.scaled(sizePx, sizePx, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            pix.setDevicePixelRatio(dpr);
            iconCache.insert(dataKey, pix);
            return pix;
        }
        pix = Utils::decodeRasterWithWic(item.iconData, sizePx);
        if (!pix.isNull())
        {
            pix.setDevicePixelRatio(dpr);
            iconCache.insert(dataKey, pix);
            return pix;
        }
    }

    key = source.toLower() + QStringLiteral("|") + QString::number(sizePx);
    if (iconCache.contains(key))
        return iconCache.value(key);

    QString path = source;
    int comma = path.lastIndexOf(',');
    if (comma > 0)
    {
        bool ok = false;
        path.mid(comma + 1).trimmed().toInt(&ok);
        if (ok)
            path = path.left(comma).trimmed();
    }
    if (path.size() >= 2 && path.startsWith('"') && path.endsWith('"'))
        path = path.mid(1, path.size() - 2);

    QIcon icon;
    QFileInfo fi(path);
    if (fi.exists())
    {
        // For .ico files, request a pixmap sized for the current screen DPI so it doesn't get upscaled and blurry.
        const QString suffixLower = fi.suffix().toLower();
        if (suffixLower == QStringLiteral("ico"))
        {
            QIcon ico(fi.absoluteFilePath());
            QPixmap pix = ico.pixmap(QSize(sizePx, sizePx), dpr);
            if (!pix.isNull())
            {
                iconCache.insert(key, pix);
                return pix;
            }
        }

        // For executables and .ico files, prefer extracting the actual icon for sharpness.
        const QString suffix = fi.suffix().toLower();
        const bool isImage = (suffix == QStringLiteral("png") || suffix == QStringLiteral("jpg") || suffix == QStringLiteral("jpeg")
            || suffix == QStringLiteral("bmp") || suffix == QStringLiteral("gif") || suffix == QStringLiteral("webp")
            || suffix == QStringLiteral("tif") || suffix == QStringLiteral("tiff"));
        if (suffix == QStringLiteral("exe") || suffix == QStringLiteral("dll") || suffix == QStringLiteral("ico") || isImage)
        {
            QPixmap extracted = Utils::extractFileIconPixmap(fi.absoluteFilePath(), sizePx);
            if (!extracted.isNull())
            {
                extracted.setDevicePixelRatio(dpr);
                iconCache.insert(key, extracted);
                return extracted;
            }
        }

        QFileIconProvider provider;
        icon = provider.icon(fi);
    }
    else
    {
        // Handle virtual AppsFolder targets (e.g. Explorer: shell:AppsFolder\Microsoft.Windows.Explorer).
        if (path.startsWith(QStringLiteral("shell:AppsFolder\\"), Qt::CaseInsensitive) ||
            path.startsWith(QStringLiteral("shell:AppsFolder/"), Qt::CaseInsensitive))
        {
            QPixmap extracted = Utils::extractAppsFolderIconPixmap(path, sizePx);
            if (!extracted.isNull())
            {
                extracted.setDevicePixelRatio(dpr);
                iconCache.insert(key, extracted);
                return extracted;
            }
        }

        // Handle general shell parsing names (e.g. Recycle Bin: shell:RecycleBinFolder).
        if (path.startsWith(QStringLiteral("shell:"), Qt::CaseInsensitive) ||
            path.startsWith(QStringLiteral("::{"), Qt::CaseInsensitive))
        {
            QPixmap extracted = Utils::extractShellParsingNameIconPixmap(path, sizePx);
            if (!extracted.isNull())
            {
                extracted.setDevicePixelRatio(dpr);
                iconCache.insert(key, extracted);
                return extracted;
            }
        }
    }
    if (icon.isNull())
        icon = style()->standardIcon(QStyle::SP_FileIcon);

    QPixmap pix = icon.pixmap(QSize(sizePx, sizePx), dpr);
    iconCache.insert(key, pix);
    return pix;
}

DockContainerWidget::Hit DockContainerWidget::hitTest(const QPoint& pos) const
{
    if (!(editMode || contextMenuSuppressed))
        return Hit::None;

    QRect tl(0, 0, HandleSize, HandleSize);
    QRect tr(width() - HandleSize, 0, HandleSize, HandleSize);
    QRect bl(0, height() - HandleSize, HandleSize, HandleSize);
    QRect br(width() - HandleSize, height() - HandleSize, HandleSize, HandleSize);

    if (tl.contains(pos))
        return Hit::TopLeft;
    if (tr.contains(pos))
        return Hit::TopRight;
    if (bl.contains(pos))
        return Hit::BottomLeft;
    if (br.contains(pos))
        return Hit::BottomRight;
    return Hit::Move;
}

QRect DockContainerWidget::clampToParent(const QRect& r) const
{
    QRect result = r;
    if (result.width() < MinWidth)
        result.setWidth(MinWidth);
    if (result.height() < MinHeight)
        result.setHeight(MinHeight);

    QWidget* p = parentWidget();
    if (!p)
        return result;

    QRect bounds = p->rect();
    if (result.left() < bounds.left())
        result.moveLeft(bounds.left());
    if (result.top() < bounds.top())
        result.moveTop(bounds.top());
    if (result.right() > bounds.right())
        result.moveRight(bounds.right());
    if (result.bottom() > bounds.bottom())
        result.moveBottom(bounds.bottom());
    return result;
}

void DockContainerWidget::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::RightButton && contextMenuSuppressed)
    {
        event->accept();
        return;
    }

    if (event->button() != Qt::LeftButton)
        return;

    const QSettings settings(QStringLiteral("EdgeDock"), QStringLiteral("DeskDock"));
    const bool reserveLabelSpace = true;
    const int iconSize = itemIconSizeFromSettings();
    const QSize cell = itemCellSizeFor(reserveLabelSpace, iconSize);
    const GridLayout grid = computeGridLayout(size(), launchItems.size(), cell);
    const int scroll = qBound(0, scrollOffsetY, qMax(0, grid.totalHeightPx - grid.itemsArea.height()));

    const bool interactionEditing = editMode || contextMenuSuppressed;
    if (!interactionEditing)
    {
        if (pickDestinationMode)
        {
            emit containerClicked(model.id);
            event->accept();
            return;
        }

        const int idx = indexAtPos(event->pos(), grid, launchItems.size(), cell, scroll);
        if (idx != selectedLaunchIndex)
        {
            selectedLaunchIndex = idx;
            update();
        }
        event->accept();
        return;
    }

    const int idx = indexAtPos(event->pos(), grid, launchItems.size(), cell, scroll);
    if (idx >= 0 && idx < launchItemContainerIds.size())
    {
        const QRect cellRect = cellRectForIndexWithScroll(idx, grid, launchItems.size(), cell, scroll);
        if (itemDeleteButtonRect(cellRect).contains(event->pos()))
        {
            emit launchItemDeleteRequested(model.id, launchItemContainerIds[idx]);
            event->accept();
            return;
        }
    }

    // In edit mode: clicking an icon starts an in-container reorder drag (like mobile home screens).
    // Container move/resize only happens when clicking outside the icon grid.
    const bool canReorder = (launchItems.size() == launchItemContainerIds.size()) && idx >= 0 && idx < launchItems.size();
    if (canReorder)
    {
        itemCellVisualPos.clear();
        for (const auto& a : itemCellAnims)
        {
            if (a)
                a->stop();
        }
        itemCellAnims.clear();

        const int itemCount = launchItems.size();
        for (int i = 0; i < itemCount; ++i)
        {
            const QRect r = cellRectForIndexWithScroll(i, grid, itemCount, cell, scroll);
            if (!r.isNull())
                itemCellVisualPos.insert(launchItems[i].id, r.topLeft());
        }

        iconDragging = true;
        iconReorderDirty = false;
        iconDragIndex = idx;
        iconDragItemId = launchItems[idx].id;

        const QRect dragCell = cellRectForIndexWithScroll(idx, grid, itemCount, cell, scroll);
        iconDragCellPos = dragCell.topLeft();
        iconDragOffset = event->pos() - dragCell.topLeft();

        setCursor(Qt::ClosedHandCursor);
        grabMouse();
        event->accept();
        return;
    }

    activeHit = hitTest(event->pos());
    dragStart = event->globalPosition().toPoint();
    originalRect = geometry();

    if (activeHit == Hit::Move)
        dragging = true;
    else
        resizing = true;

    grabMouse();
    event->accept();
}

void DockContainerWidget::mouseMoveEvent(QMouseEvent* event)
{
    const bool interactionEditing = editMode || contextMenuSuppressed;

    if (interactionEditing && !dragging && !resizing)
        updateHoverCursor(event->pos());

    if (editMode && iconDragging)
    {
        const bool reserveLabelSpace = true;
        const int iconSize = itemIconSizeFromSettings();
        const QSize cell = itemCellSizeFor(reserveLabelSpace, iconSize);
        const GridLayout grid = computeGridLayout(size(), launchItems.size(), cell);
        const int scroll = qBound(0, scrollOffsetY, qMax(0, grid.totalHeightPx - grid.itemsArea.height()));

        iconDragCellPos = QPointF(event->pos() - iconDragOffset);

        const QPoint center(qRound(iconDragCellPos.x() + cell.width() / 2.0),
                            qRound(iconDragCellPos.y() + cell.height() / 2.0));
        const int targetIndex = clampedIndexForPos(center, grid, launchItems.size(), cell, scroll);
        if (targetIndex >= 0 && targetIndex != iconDragIndex)
        {
            moveVectorItem(launchItems, iconDragIndex, targetIndex);
            moveVectorItem(launchItemContainerIds, iconDragIndex, targetIndex);
            iconDragIndex = targetIndex;
            iconReorderDirty = true;

            const int itemCount = launchItems.size();
            for (int i = 0; i < itemCount; ++i)
            {
                const QUuid id = launchItems[i].id;
                const QRect targetRect = cellRectForIndexWithScroll(i, grid, itemCount, cell, scroll);
                if (targetRect.isNull())
                    continue;
                if (id == iconDragItemId)
                    continue;

                const QPointF target = targetRect.topLeft();
                const QPointF start = itemCellVisualPos.value(id, target);
                if (start == target)
                {
                    itemCellVisualPos[id] = target;
                    continue;
                }

                if (itemCellAnims.contains(id) && itemCellAnims.value(id))
                {
                    itemCellAnims.value(id)->stop();
                    itemCellAnims.value(id)->deleteLater();
                }

                auto* anim = new QVariantAnimation(this);
                anim->setDuration(140);
                anim->setEasingCurve(QEasingCurve::OutCubic);
                anim->setStartValue(start);
                anim->setEndValue(target);
                connect(anim, &QVariantAnimation::valueChanged, this, [this, id](const QVariant& v)
                {
                    itemCellVisualPos[id] = v.toPointF();
                    update();
                });
                connect(anim, &QVariantAnimation::finished, this, [this, id, anim]()
                {
                    itemCellAnims.remove(id);
                    anim->deleteLater();
                });
                itemCellAnims[id] = anim;
                anim->start();
            }
        }

        update();
        event->accept();
        return;
    }

    if (!interactionEditing || (!dragging && !resizing))
        return;

    QPoint current = event->globalPosition().toPoint();
    QPoint delta = current - dragStart;
    QRect next = originalRect;

    if (dragging)
    {
        next.moveTopLeft(originalRect.topLeft() + delta);
    }
    else if (resizing)
    {
        int minWidth = MinWidth;
        int minHeight = MinHeight;
        if (embeddedWidget)
        {
            if (auto* nowPlaying = qobject_cast<NowPlayingComposableWidget*>(embeddedWidget))
            {
                const QSize contentMin = nowPlaying->minimumContentSize();
                minWidth = qMax(minWidth, contentMin.width());
                minHeight = qMax(minHeight, contentMin.height());
            }
        }

        int left = originalRect.left();
        int top = originalRect.top();
        int right = originalRect.right();
        int bottom = originalRect.bottom();

        switch (activeHit)
        {
            case Hit::TopLeft:
                left = qMin(originalRect.left() + delta.x(), originalRect.right() - minWidth + 1);
                top = qMin(originalRect.top() + delta.y(), originalRect.bottom() - minHeight + 1);
                break;
            case Hit::TopRight:
                right = qMax(originalRect.right() + delta.x(), originalRect.left() + minWidth - 1);
                top = qMin(originalRect.top() + delta.y(), originalRect.bottom() - minHeight + 1);
                break;
            case Hit::BottomLeft:
                left = qMin(originalRect.left() + delta.x(), originalRect.right() - minWidth + 1);
                bottom = qMax(originalRect.bottom() + delta.y(), originalRect.top() + minHeight - 1);
                break;
            case Hit::BottomRight:
                right = qMax(originalRect.right() + delta.x(), originalRect.left() + minWidth - 1);
                bottom = qMax(originalRect.bottom() + delta.y(), originalRect.top() + minHeight - 1);
                break;
            default:
                break;
        }

        next = QRect(QPoint(left, top), QPoint(right, bottom));
    }

    next = clampToParent(next);
    if (next != geometry())
    {
        setGeometry(next);
        emit containerGeometryChanged(model.id, next);
    }
    event->accept();
}

void DockContainerWidget::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton)
        return;

    if (editMode && iconDragging)
    {
        const bool reserveLabelSpace = true;
        const int iconSize = itemIconSizeFromSettings();
        const QSize cell = itemCellSizeFor(reserveLabelSpace, iconSize);
        const GridLayout grid = computeGridLayout(size(), launchItems.size(), cell);
        const int scroll = qBound(0, scrollOffsetY, qMax(0, grid.totalHeightPx - grid.itemsArea.height()));

        const int itemCount = launchItems.size();
        const QRect targetRect = cellRectForIndexWithScroll(iconDragIndex, grid, itemCount, cell, scroll);
        if (!targetRect.isNull() && !iconDragItemId.isNull())
        {
            const QPointF start = iconDragCellPos;
            const QPointF target = targetRect.topLeft();
            itemCellVisualPos[iconDragItemId] = start;

            if (itemCellAnims.contains(iconDragItemId) && itemCellAnims.value(iconDragItemId))
            {
                itemCellAnims.value(iconDragItemId)->stop();
                itemCellAnims.value(iconDragItemId)->deleteLater();
            }

            const QUuid dragId = iconDragItemId;
            auto* anim = new QVariantAnimation(this);
            anim->setDuration(160);
            anim->setEasingCurve(QEasingCurve::OutCubic);
            anim->setStartValue(start);
            anim->setEndValue(target);
            connect(anim, &QVariantAnimation::valueChanged, this, [this, dragId](const QVariant& v)
            {
                itemCellVisualPos[dragId] = v.toPointF();
                update();
            });
            connect(anim, &QVariantAnimation::finished, this, [this, dragId, anim]()
            {
                itemCellAnims.remove(dragId);
                anim->deleteLater();
            });
            itemCellAnims[dragId] = anim;
            anim->start();
        }

        iconDragging = false;
        releaseMouse();
        setCursor(Qt::OpenHandCursor);

        if (iconReorderDirty && !model.id.isNull() && launchItemContainerIds.size() == launchItems.size())
            emit launchItemsReordered(model.id, launchItemContainerIds);

        iconReorderDirty = false;
        event->accept();
        return;
    }

    if (dragging || resizing)
    {
        dragging = false;
        resizing = false;
        releaseMouse();
        emit containerInteractionFinished(model.id, geometry());
        event->accept();
    }
}

void DockContainerWidget::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton || editMode)
        return;

    const QSettings settings(QStringLiteral("EdgeDock"), QStringLiteral("DeskDock"));
    const bool reserveLabelSpace = true;
    const int iconSize = itemIconSizeFromSettings();
    const QSize cell = itemCellSizeFor(reserveLabelSpace, iconSize);
    const GridLayout grid = computeGridLayout(size(), launchItems.size(), cell);
    const int scroll = qBound(0, scrollOffsetY, qMax(0, grid.totalHeightPx - grid.itemsArea.height()));
    const int idx = indexAtPos(event->pos(), grid, launchItems.size(), cell, scroll);
    if (idx >= 0 && idx < launchItems.size())
    {
        const auto& item = launchItems[idx];
        const QString fp = item.filePath.trimmed();
        if (!fp.isEmpty())
        {
            Win32Helper::shellOpen(item.filePath, item.arguments, item.workingDirectory);
        }
        event->accept();
    }
}

void DockContainerWidget::enterEvent(QEnterEvent* event)
{
    hoverInside = true;
    if (dockActive && !editMode && !forceExpanded && !forceDockCollapsed)
    {
        dockCollapseTimer->stop();
        if (dockCollapsed)
        {
            dockCollapsed = false;
            animateTo(dockExpandedGeom);
        }
        raise();
    }
    QWidget::enterEvent(event);
}

void DockContainerWidget::leaveEvent(QEvent* event)
{
    if (contextMenuOpen)
    {
        // While a context menu is open, Qt may send leave events as the cursor moves over the menu window.
        // Treat that as still-hovering so dock containers don't auto-collapse mid-menu.
        QWidget::leaveEvent(event);
        return;
    }

    hoverInside = false;
    if (dockActive && !editMode && !forceExpanded && !forceDockCollapsed)
    {
        dockCollapseTimer->setInterval(dockHideDelayMsFromSettings());
        dockCollapseTimer->start();
    }

    unsetCursor();
    QWidget::leaveEvent(event);
}

void DockContainerWidget::updateHoverCursor(const QPoint& localPos)
{
    if (!(editMode || contextMenuSuppressed))
    {
        unsetCursor();
        return;
    }

    if (iconDragging)
    {
        setCursor(Qt::ClosedHandCursor);
        return;
    }

    const QSettings settings(QStringLiteral("EdgeDock"), QStringLiteral("DeskDock"));
    const bool reserveLabelSpace = true;
    const int iconSize = itemIconSizeFromSettings();
    const QSize cell = itemCellSizeFor(reserveLabelSpace, iconSize);
    const GridLayout grid = computeGridLayout(size(), launchItems.size(), cell);
    const int scroll = qBound(0, scrollOffsetY, qMax(0, grid.totalHeightPx - grid.itemsArea.height()));
    const int idx = indexAtPos(localPos, grid, launchItems.size(), cell, scroll);
    if (idx >= 0 && idx < launchItemContainerIds.size())
    {
        const QRect cellRect = cellRectForIndexWithScroll(idx, grid, launchItems.size(), cell, scroll);
        if (itemDeleteButtonRect(cellRect).contains(localPos))
        {
            setCursor(Qt::PointingHandCursor);
            return;
        }
        setCursor(Qt::OpenHandCursor);
        return;
    }

    Hit hit = hitTest(localPos);
    if (hit == Hit::Move)
        setCursor(Qt::SizeAllCursor);
    else
        unsetCursor();
}

void DockContainerWidget::contextMenuEvent(QContextMenuEvent* event)
{
    if (contextMenuSuppressed)
    {
        event->accept();
        return;
    }

    if (embeddedWidget)
    {
        QMenu menu(this);
        QAction* editAction = menu.addAction(QString::fromUtf16(u"\u7f16\u8f91"));
        QAction* deleteAction = menu.addAction(QString::fromUtf16(u"\u5220\u9664"));
        QAction* selected = menu.exec(event->globalPos());
        if (selected == editAction)
            emit editRequested(model.id);
        else if (selected == deleteAction)
            emit deleteRequested(model.id);
        return;
    }

    if (pickDestinationMode)
        return;

    const QSettings settings(QStringLiteral("EdgeDock"), QStringLiteral("DeskDock"));
    const bool reserveLabelSpace = true;
    const int iconSize = itemIconSizeFromSettings();
    const QSize cell = itemCellSizeFor(reserveLabelSpace, iconSize);
    const GridLayout grid = computeGridLayout(size(), launchItems.size(), cell);
    const int scroll = qBound(0, scrollOffsetY, qMax(0, grid.totalHeightPx - grid.itemsArea.height()));
    const int idx = indexAtPos(event->pos(), grid, launchItems.size(), cell, scroll);
    if (idx < 0 || idx >= launchItems.size())
        return;

    QMenu menu(this);
    QAction* removeAction = menu.addAction(QString::fromUtf16(u"\u4ece\u8be5\u5bb9\u5668\u79fb\u9664"));
    QAction* moveAction = menu.addAction(QString::fromUtf16(u"\u79fb\u52a8\u5230\u2026"));
    QAction* copyAction = menu.addAction(QString::fromUtf16(u"\u590d\u5236\u5230\u2026"));

    QAction* customIconAction = nullptr;
    QAction* clearCustomIconAction = nullptr;
    const QUuid containerItemId =
        (idx >= 0 && idx < launchItemContainerIds.size()) ? launchItemContainerIds[idx] : QUuid();
    if (!containerItemId.isNull())
    {
        menu.addSeparator();
        customIconAction = menu.addAction(QString::fromUtf16(u"\u81ea\u5b9a\u4e49\u56fe\u6807\u2026"));
        clearCustomIconAction = menu.addAction(QString::fromUtf16(u"\u6e05\u9664\u81ea\u5b9a\u4e49\u56fe\u6807"));
    }
    // Keep dock containers expanded while the menu is open.
    contextMenuOpen = true;
    hoverInside = true;
    if (dockActive && !forceExpanded && dockCollapseTimer)
        dockCollapseTimer->stop();
    if (dockActive && dockCollapsed)
    {
        dockCollapsed = false;
        animateTo(dockExpandedGeom);
    }

    QAction* selected = menu.exec(event->globalPos());

    contextMenuOpen = false;
    // If the cursor is not over us after closing the menu, re-arm auto-collapse.
    const QPoint local = mapFromGlobal(QCursor::pos());
    if (!rect().contains(local))
    {
        hoverInside = false;
        if (dockActive && !editMode && !forceExpanded && dockCollapseTimer)
        {
            dockCollapseTimer->setInterval(dockHideDelayMsFromSettings());
            dockCollapseTimer->start();
        }
    }
    if (!selected)
        return;

    if (selected == removeAction)
    {
        if (idx >= 0 && idx < launchItemContainerIds.size() && !launchItemContainerIds[idx].isNull())
        {
            emit launchItemDeleteRequested(model.id, launchItemContainerIds[idx]);
        }
        else
        {
            const QString fp = launchItems[idx].filePath.trimmed();
            if (!fp.isEmpty())
                emit tempLaunchItemDismissRequested(model.id, fp);
        }
        return;
    }

    if (customIconAction && selected == customIconAction)
    {
        const QString suggested = launchItems[idx].filePath.trimmed().isEmpty() ? launchItems[idx].iconPath.trimmed()
                                                                               : launchItems[idx].filePath.trimmed();
        emit launchItemChooseCustomIconRequested(model.id, containerItemId, suggested);
        return;
    }
    if (clearCustomIconAction && selected == clearCustomIconAction)
    {
        emit launchItemClearCustomIconRequested(model.id, containerItemId);
        return;
    }

    if (selected == moveAction)
    {
        emitTransferRequest(idx, false);
        return;
    }
    if (selected == copyAction)
    {
        emitTransferRequest(idx, true);
        return;
    }
}

void DockContainerWidget::scheduleDockUpdate()
{
    QTimer::singleShot(0, this, [this]()
    {
        applyDockIfNeeded();
    });
}

void DockContainerWidget::applyDockIfNeeded()
{
    if (editMode)
        return;

    if (model.mode != Models::ContainerMode::Dock || !model.dockSide.has_value())
    {
        dockActive = false;
        dockCollapsed = false;
        dockCollapseTimer->stop();
        if (dockAnim)
        {
            dockAnim->stop();
            dockAnim->deleteLater();
            dockAnim = nullptr;
        }
        return;
    }

    dockActive = true;
    updateDockTargets();

    if (forceDockCollapsed)
    {
        setGeometry(dockCollapsedGeom);
        dockCollapsed = true;
        dockCollapseTimer->stop();
        return;
    }

    setGeometry(dockExpandedGeom);
    dockCollapsed = false;
    if (!forceExpanded)
    {
        dockCollapseTimer->setInterval(dockHideDelayMsFromSettings());
        dockCollapseTimer->start();
    }
}

void DockContainerWidget::updateDockTargets()
{
    QWidget* p = parentWidget();
    if (!p || !model.dockSide.has_value())
        return;

    const QRect currentLocal = geometry();
    const QPoint parentGlobalTopLeft = p->mapToGlobal(QPoint(0, 0));
    const QRect currentGlobal(currentLocal.topLeft() + parentGlobalTopLeft, currentLocal.size());

    QScreen* screen = QGuiApplication::screenAt(currentGlobal.center());
    if (!screen)
        screen = QGuiApplication::primaryScreen();
    const QRect bounds = screen ? screen->availableGeometry() : QRect(0, 0, 1920, 1080);

    const QRect expandedGlobal = snappedExpandedGlobalRect(currentGlobal, bounds, *model.dockSide);
    const QRect collapsedGlobal = collapsedGlobalRectFromExpanded(expandedGlobal, bounds, *model.dockSide);

    const QPoint expandedLocalTopLeft = p->mapFromGlobal(expandedGlobal.topLeft());
    const QPoint collapsedLocalTopLeft = p->mapFromGlobal(collapsedGlobal.topLeft());

    dockExpandedGeom = QRect(expandedLocalTopLeft, expandedGlobal.size());
    dockCollapsedGeom = QRect(collapsedLocalTopLeft, collapsedGlobal.size());
}

void DockContainerWidget::animateTo(const QRect& target)
{
    if (dockAnim)
    {
        dockAnim->stop();
        dockAnim->deleteLater();
        dockAnim = nullptr;
    }

    dockAnim = new QPropertyAnimation(this, "geometry", this);
    dockAnim->setDuration(180);
    dockAnim->setStartValue(geometry());
    dockAnim->setEndValue(target);
    dockAnim->setEasingCurve(QEasingCurve::OutCubic);
    dockAnim->start(QAbstractAnimation::DeleteWhenStopped);
    connect(dockAnim, &QPropertyAnimation::finished, this, [this]()
    {
        dockAnim = nullptr;
    });
}

void DockContainerWidget::emitTransferRequest(int launchIndex, bool copy)
{
    if (launchIndex < 0 || launchIndex >= launchItems.size())
        return;

    const Models::LaunchItem& item = launchItems[launchIndex];
    const QUuid containerItemId =
        (launchIndex >= 0 && launchIndex < launchItemContainerIds.size()) ? launchItemContainerIds[launchIndex] : QUuid();
    const QUuid launchItemId = containerItemId.isNull() ? QUuid() : item.id;

    emit iconTransferRequested(
        model.id,
        containerItemId,
        launchItemId,
        item.filePath.trimmed(),
        item.arguments.trimmed(),
        item.workingDirectory.trimmed(),
        item.name.trimmed(),
        copy);
}
