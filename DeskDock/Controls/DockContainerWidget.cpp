#include "Controls/DockContainerWidget.h"
#include "Utils/Win32Helper.h"
#include <QFileIconProvider>
#include <QFileInfo>
#include <QContextMenuEvent>
#include <QGuiApplication>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QSet>
#include <QSettings>
#include <QStyle>
#include <QPropertyAnimation>
#include <QScreen>
#include <QTimer>
#include <QUrl>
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

    int itemCellSizeFor(bool showAnyLabels)
    {
        return showAnyLabels ? ItemCellSizeWithLabel : ItemCellSize;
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

    int launchIndexAt(const QPoint& pos, const QSize& widgetSize, int itemCount, int cellSize)
    {
        if (itemCount <= 0)
            return -1;

        QRect itemsArea(ItemPadding, ItemHeaderBottom,
                        widgetSize.width() - ItemPadding * 2,
                        widgetSize.height() - ItemHeaderBottom - ItemPadding);
        if (!itemsArea.contains(pos))
            return -1;

        const int cols = qMax(1, itemsArea.width() / cellSize);
        const int maxRows = qMax(1, itemsArea.height() / cellSize);
        const int maxCount = cols * maxRows;
        const int count = qMin(maxCount, itemCount);

        const int col = (pos.x() - itemsArea.left()) / cellSize;
        const int row = (pos.y() - itemsArea.top()) / cellSize;
        const int index = row * cols + col;
        if (index < 0 || index >= count)
            return -1;
        return index;
    }

    QRect cellRectForIndex(int index, const QSize& widgetSize, int itemCount, int cellSize)
    {
        if (itemCount <= 0 || index < 0)
            return QRect();

        QRect itemsArea(ItemPadding, ItemHeaderBottom,
                        widgetSize.width() - ItemPadding * 2,
                        widgetSize.height() - ItemHeaderBottom - ItemPadding);
        if (itemsArea.isEmpty())
            return QRect();

        const int cols = qMax(1, itemsArea.width() / cellSize);
        const int maxRows = qMax(1, itemsArea.height() / cellSize);
        const int maxCount = cols * maxRows;
        const int count = qMin(maxCount, itemCount);
        if (index >= count)
            return QRect();

        const int row = index / cols;
        const int col = index % cols;
        return QRect(itemsArea.left() + col * cellSize,
                     itemsArea.top() + row * cellSize,
                     cellSize,
                     cellSize);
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

    dockCollapseTimer = new QTimer(this);
    dockCollapseTimer->setSingleShot(true);
    dockCollapseTimer->setInterval(dockHideDelayMsFromSettings());
    connect(dockCollapseTimer, &QTimer::timeout, this, [this]()
    {
        if (!dockActive || editMode || hoverInside)
            return;
        if (!dockCollapsed)
        {
            dockCollapsed = true;
            animateTo(dockCollapsedGeom);
        }
    });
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
}

const Models::DockContainer& DockContainerWidget::container() const
{
    return model;
}

void DockContainerWidget::setContainer(const Models::DockContainer& value)
{
    model = value;
    update();
    scheduleDockUpdate();
}

void DockContainerWidget::setLaunchItems(const QVector<Models::LaunchItem>& items, const QVector<QUuid>& containerItemIds)
{
    launchItems = items;
    launchItemContainerIds = containerItemIds;
    if (launchItemContainerIds.size() != launchItems.size())
        launchItemContainerIds.clear();
    if (selectedLaunchIndex >= launchItems.size())
        selectedLaunchIndex = -1;
    update();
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
        scheduleDockUpdate();
    }
}

void DockContainerWidget::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    QRectF r = rect().adjusted(1, 1, -1, -1);
    QColor fill(255, 255, 255, 64);
    QColor border(255, 255, 255, 128);

    p.setBrush(fill);
    QPen pen(border, 1);
    if (editMode)
        pen.setStyle(Qt::DashLine);
    p.setPen(pen);
    p.drawRoundedRect(r, 10, 10);

    p.setPen(QColor(255, 255, 255, 220));
    QString title = model.name.isEmpty() ? QStringLiteral("容器") : model.name;
    p.drawText(QRect(10, 6, width() - 20, 20), Qt::AlignLeft | Qt::AlignVCenter, title);

    const int headerBottom = ItemHeaderBottom;
    const int padding = ItemPadding;

    QSettings settings(QStringLiteral("EdgeDock"), QStringLiteral("DeskDock"));
    const bool showFileNames = settings.value(QStringLiteral("display/show_file_name"), true).toBool();
    const bool showAppNames = settings.value(QStringLiteral("display/show_app_name"), false).toBool();
    const bool showAnyLabels = showFileNames || showAppNames;
    const int iconSize = itemIconSizeFromSettings();
    const int cell = itemCellSizeFor(showAnyLabels);

    QRect itemsArea(padding, headerBottom, width() - padding * 2, height() - headerBottom - padding);
    if (!itemsArea.isEmpty() && !launchItems.isEmpty())
    {
        const int cols = qMax(1, itemsArea.width() / cell);
        const int maxRows = qMax(1, itemsArea.height() / cell);
        const int maxCount = cols * maxRows;

        const int count = qMin(maxCount, launchItems.size());
        for (int i = 0; i < count; ++i)
        {
            const int row = i / cols;
            const int col = i % cols;
            QRect cellRect(itemsArea.left() + col * cell, itemsArea.top() + row * cell, cell, cell);

            const auto& item = launchItems[i];
            const bool isApp = isAppLaunchItem(item);
            const bool showName = isApp ? showAppNames : showFileNames;
            QRect textRect;
            if (showName)
                textRect = QRect(cellRect.left() + 4, cellRect.bottom() - 20, cellRect.width() - 8, 16);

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
                int iconX = cellRect.left() + (cell - iconSize) / 2;
                int iconY = cellRect.top() + (cell - iconSize) / 2;
                if (showName)
                {
                    const int iconTop = cellRect.top() + 6;
                    const int maxIconBottom = textRect.top() - 4;
                    iconY = qMin(iconTop, maxIconBottom - iconSize);
                }
                p.drawPixmap(QRect(QPoint(iconX, iconY), QSize(iconSize, iconSize)), pix);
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

            if (editMode && i < launchItemContainerIds.size())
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
        }
    }

    if (editMode)
    {
        p.setBrush(QColor(255, 255, 255, 200));
        p.setPen(QColor(255, 255, 255, 160));

        QRect tl(0, 0, HandleSize, HandleSize);
        QRect tr(width() - HandleSize, 0, HandleSize, HandleSize);
        QRect bl(0, height() - HandleSize, HandleSize, HandleSize);
        QRect br(width() - HandleSize, height() - HandleSize, HandleSize, HandleSize);
        p.drawEllipse(tl);
        p.drawEllipse(tr);
        p.drawEllipse(bl);
        p.drawEllipse(br);
    }
}

QPixmap DockContainerWidget::resolveItemIcon(const Models::LaunchItem& item, int size) const
{
    QString key;
    QString source = item.iconPath.trimmed();
    if (source.isEmpty())
        source = item.filePath.trimmed();

    key = source.toLower() + QStringLiteral("|") + QString::number(size);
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
        QFileIconProvider provider;
        icon = provider.icon(fi);
    }
    if (icon.isNull())
        icon = style()->standardIcon(QStyle::SP_FileIcon);

    QPixmap pix = icon.pixmap(size, size);
    if (!pix.isNull())
    {
        const qreal dpr = pix.devicePixelRatioF();
        const int logicalWidth = qMax(1, qRound(pix.width() / dpr));
        const int logicalHeight = qMax(1, qRound(pix.height() / dpr));
        if (logicalWidth != size || logicalHeight != size)
        {
            pix = pix.scaled(size, size, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            pix.setDevicePixelRatio(1.0);
        }
    }
    iconCache.insert(key, pix);
    return pix;
}

DockContainerWidget::Hit DockContainerWidget::hitTest(const QPoint& pos) const
{
    if (!editMode)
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
    if (event->button() != Qt::LeftButton)
        return;

    const QSettings settings(QStringLiteral("EdgeDock"), QStringLiteral("DeskDock"));
    const bool showAnyLabels = settings.value(QStringLiteral("display/show_file_name"), true).toBool()
        || settings.value(QStringLiteral("display/show_app_name"), false).toBool();
    const int cell = itemCellSizeFor(showAnyLabels);

    if (!editMode)
    {
        const int idx = launchIndexAt(event->pos(), size(), launchItems.size(), cell);
        if (idx != selectedLaunchIndex)
        {
            selectedLaunchIndex = idx;
            update();
        }
        event->accept();
        return;
    }

    const int idx = launchIndexAt(event->pos(), size(), launchItems.size(), cell);
    if (idx >= 0 && idx < launchItemContainerIds.size())
    {
        const QRect cellRect = cellRectForIndex(idx, size(), launchItems.size(), cell);
        if (itemDeleteButtonRect(cellRect).contains(event->pos()))
        {
            emit launchItemDeleteRequested(model.id, launchItemContainerIds[idx]);
            event->accept();
            return;
        }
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
    if (editMode && !dragging && !resizing)
        updateHoverCursor(event->pos());

    if (!editMode || (!dragging && !resizing))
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
        switch (activeHit)
        {
            case Hit::TopLeft:
                next.setTopLeft(originalRect.topLeft() + delta);
                break;
            case Hit::TopRight:
                next.setTopRight(originalRect.topRight() + delta);
                break;
            case Hit::BottomLeft:
                next.setBottomLeft(originalRect.bottomLeft() + delta);
                break;
            case Hit::BottomRight:
                next.setBottomRight(originalRect.bottomRight() + delta);
                break;
            default:
                break;
        }
        if (next.width() < MinWidth)
            next.setWidth(MinWidth);
        if (next.height() < MinHeight)
            next.setHeight(MinHeight);
        next = next.normalized();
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
    const bool showAnyLabels = settings.value(QStringLiteral("display/show_file_name"), true).toBool()
        || settings.value(QStringLiteral("display/show_app_name"), false).toBool();
    const int cell = itemCellSizeFor(showAnyLabels);
    const int idx = launchIndexAt(event->pos(), size(), launchItems.size(), cell);
    if (idx >= 0 && idx < launchItems.size())
    {
        const auto& item = launchItems[idx];
        if (!item.filePath.trimmed().isEmpty())
            Win32Helper::shellOpen(item.filePath, item.arguments, item.workingDirectory);
        event->accept();
    }
}

void DockContainerWidget::enterEvent(QEnterEvent* event)
{
    hoverInside = true;
    if (dockActive && !editMode)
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
    hoverInside = false;
    if (dockActive && !editMode)
    {
        dockCollapseTimer->setInterval(dockHideDelayMsFromSettings());
        dockCollapseTimer->start();
    }

    unsetCursor();
    QWidget::leaveEvent(event);
}

void DockContainerWidget::updateHoverCursor(const QPoint& localPos)
{
    if (!editMode)
    {
        unsetCursor();
        return;
    }

    const QSettings settings(QStringLiteral("EdgeDock"), QStringLiteral("DeskDock"));
    const bool showAnyLabels = settings.value(QStringLiteral("display/show_file_name"), true).toBool()
        || settings.value(QStringLiteral("display/show_app_name"), false).toBool();
    const int cell = itemCellSizeFor(showAnyLabels);
    const int idx = launchIndexAt(localPos, size(), launchItems.size(), cell);
    if (idx >= 0 && idx < launchItemContainerIds.size())
    {
        const QRect cellRect = cellRectForIndex(idx, size(), launchItems.size(), cell);
        if (itemDeleteButtonRect(cellRect).contains(localPos))
        {
            setCursor(Qt::PointingHandCursor);
            return;
        }
    }

    Hit hit = hitTest(localPos);
    if (hit == Hit::Move)
        setCursor(Qt::SizeAllCursor);
    else
        unsetCursor();
}

void DockContainerWidget::contextMenuEvent(QContextMenuEvent* event)
{
    if (!editMode)
        return;

    QMenu menu(this);
    QAction* editAction = menu.addAction(QStringLiteral("编辑"));
    QAction* deleteAction = menu.addAction(QStringLiteral("删除"));
    QAction* selected = menu.exec(event->globalPos());
    if (selected == editAction)
        emit editRequested(model.id);
    else if (selected == deleteAction)
        emit deleteRequested(model.id);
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

    setGeometry(dockExpandedGeom);
    dockCollapsed = false;
    dockCollapseTimer->setInterval(dockHideDelayMsFromSettings());
    dockCollapseTimer->start();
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
