#include "Controls/DesktopCanvasWidget.h"
#include "Controls/DockContainerWidget.h"
#include "Services/DrawingService.h"
#include <QMouseEvent>
#include <QPainter>

namespace
{
    constexpr int MinDrawWidth = 80;
    constexpr int MinDrawHeight = 60;
}

DesktopCanvasWidget::DesktopCanvasWidget(QWidget* parent)
    : QWidget(parent)
    , drawingService(new DrawingService(this))
{
    setMouseTracking(true);
    setAttribute(Qt::WA_TranslucentBackground, true);
    unsetCursor();

    connect(drawingService, &DrawingService::drawingUpdated, this, [this](const QRect& rect)
    {
        previewRect = rect;
        update();
    });
    connect(drawingService, &DrawingService::drawingStarted, this, [this](const QPoint&)
    {
        setCursor(Qt::CrossCursor);
    });
    connect(drawingService, &DrawingService::drawingEnded, this, [this]()
    {
        previewRect = QRect();
        applyDefaultCursor();
        update();
    });
    connect(drawingService, &DrawingService::drawingCompleted, this, [this](const QRect& rect)
    {
        if (rect.width() >= MinDrawWidth && rect.height() >= MinDrawHeight)
        {
            emit newContainerDrawn(rect);
        }
    });
}

bool DesktopCanvasWidget::isEditMode() const
{
    return editMode;
}

void DesktopCanvasWidget::setEditMode(bool value)
{
    if (editMode == value)
        return;
    editMode = value;
    currentToolMode = ToolMode::None;
    drawingService->setEditMode(editMode);
    for (auto* w : widgetsById)
        w->setEditMode(editMode);
    previewRect = QRect();
    applyDefaultCursor();
    update();
}

void DesktopCanvasWidget::armNewContainerDrawing()
{
    if (!editMode)
        return;
    currentToolMode = ToolMode::AddContainer;
    previewRect = QRect();
    applyDefaultCursor();
    update();
}

void DesktopCanvasWidget::setToolMode(ToolMode mode)
{
    if (!editMode)
        return;

    if (mode == ToolMode::None)
    {
        if (currentToolMode == ToolMode::None)
            return;
        currentToolMode = ToolMode::None;
        previewRect = QRect();
        applyDefaultCursor();
        update();
        return;
    }

    if (currentToolMode == mode)
        currentToolMode = ToolMode::None;
    else
        currentToolMode = mode;

    previewRect = QRect();
    applyDefaultCursor();
    update();
}

DesktopCanvasWidget::ToolMode DesktopCanvasWidget::toolMode() const
{
    return currentToolMode;
}

void DesktopCanvasWidget::applyDefaultCursor()
{
    if (!editMode)
    {
        unsetCursor();
        return;
    }

    if (currentToolMode != ToolMode::None)
        setCursor(Qt::CrossCursor);
    else
        setCursor(Qt::ArrowCursor);
}

void DesktopCanvasWidget::clearContainers()
{
    const auto keys = widgetsById.keys();
    for (const auto& id : keys)
        removeContainer(id);
}

void DesktopCanvasWidget::setContainers(const QVector<Models::DockContainer>& containers)
{
    clearContainers();
    for (const auto& c : containers)
        addContainer(c);
}

DockContainerWidget* DesktopCanvasWidget::addContainer(const Models::DockContainer& container)
{
    if (widgetsById.contains(container.id))
        return widgetsById.value(container.id);

    auto* w = new DockContainerWidget(this);
    w->setContainer(container);
    w->setEditMode(editMode);
    w->setGeometry(container.positionX, container.positionY, container.width, container.height);
    w->show();
    widgetsById.insert(container.id, w);

    connect(w, &DockContainerWidget::containerGeometryChanged, this, &DesktopCanvasWidget::containerGeometryChanged);
    connect(w, &DockContainerWidget::containerInteractionFinished, this, &DesktopCanvasWidget::containerInteractionFinished);
    connect(w, &DockContainerWidget::containerClicked, this, &DesktopCanvasWidget::containerClicked);
    connect(w, &DockContainerWidget::editRequested, this, &DesktopCanvasWidget::editRequested);
    connect(w, &DockContainerWidget::deleteRequested, this, &DesktopCanvasWidget::deleteRequested);
    connect(w, &DockContainerWidget::launchItemDeleteRequested, this, &DesktopCanvasWidget::launchItemDeleteRequested);
    connect(w, &DockContainerWidget::tempLaunchItemDismissRequested, this, &DesktopCanvasWidget::tempLaunchItemDismissRequested);
    connect(w, &DockContainerWidget::launchItemsReordered, this, &DesktopCanvasWidget::launchItemsReordered);
    connect(w, &DockContainerWidget::launchItemChooseCustomIconRequested, this, &DesktopCanvasWidget::launchItemChooseCustomIconRequested);
    connect(w, &DockContainerWidget::launchItemClearCustomIconRequested, this, &DesktopCanvasWidget::launchItemClearCustomIconRequested);
    connect(w, &DockContainerWidget::iconTransferRequested, this, &DesktopCanvasWidget::iconTransferRequested);

    return w;
}

void DesktopCanvasWidget::removeContainer(const QUuid& id)
{
    DockContainerWidget* w = widgetsById.take(id);
    if (!w)
        return;
    w->deleteLater();
}

DockContainerWidget* DesktopCanvasWidget::containerWidget(const QUuid& id) const
{
    return widgetsById.value(id, nullptr);
}

void DesktopCanvasWidget::refreshContainerDisplay()
{
    for (auto* w : widgetsById)
    {
        w->refreshDisplaySettings();
        w->refreshDockHoverStaySetting();
        w->update();
    }
}

void DesktopCanvasWidget::setForceExpandedAll(bool value)
{
    for (auto* w : widgetsById)
        w->setForceExpanded(value);
}

void DesktopCanvasWidget::setPickDestinationModeAll(bool value)
{
    for (auto* w : widgetsById)
        w->setPickDestinationMode(value);
}

void DesktopCanvasWidget::setForceDockCollapsedDockLaunchContainers(bool value)
{
    for (auto* w : widgetsById)
    {
        if (!w)
            continue;
        const auto& c = w->container();
        if (c.mode != Models::ContainerMode::Dock)
            continue;
        if (w->hasEmbeddedWidget())
            continue;
        w->setForceDockCollapsed(value);
    }
}

void DesktopCanvasWidget::paintEvent(QPaintEvent*)
{
    if (!editMode || currentToolMode != ToolMode::AddContainer || previewRect.isNull())
        return;

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    QColor fill(255, 255, 255, 32);
    QColor border(255, 255, 255, 140);
    QPen pen(border, 1);
    pen.setStyle(Qt::DashLine);

    p.setPen(pen);
    p.setBrush(fill);
    p.drawRoundedRect(previewRect.adjusted(0, 0, -1, -1), 10, 10);
}

void DesktopCanvasWidget::mousePressEvent(QMouseEvent* event)
{
    if (!editMode || currentToolMode != ToolMode::AddContainer || event->button() != Qt::LeftButton)
        return;

    QWidget* child = childAt(event->pos());
    if (child && child != this)
        return;

    drawingService->handleMouseDown(event->pos());
    event->accept();
}

void DesktopCanvasWidget::mouseMoveEvent(QMouseEvent* event)
{
    if (!editMode || currentToolMode != ToolMode::AddContainer)
        return;
    drawingService->handleMouseMove(event->pos());
    event->accept();
}

void DesktopCanvasWidget::mouseReleaseEvent(QMouseEvent* event)
{
    if (!editMode || currentToolMode != ToolMode::AddContainer || event->button() != Qt::LeftButton)
        return;
    drawingService->handleMouseUp(event->pos());
    event->accept();
}
