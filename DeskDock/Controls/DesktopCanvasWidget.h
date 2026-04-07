#pragma once

#include "Models/DockContainer.h"
#include <QHash>
#include <QWidget>

class DockContainerWidget;
class DrawingService;

class DesktopCanvasWidget : public QWidget
{
    Q_OBJECT

public:
    enum class ToolMode
    {
        None,
        AddContainer,
        EditContainer
    };

    explicit DesktopCanvasWidget(QWidget* parent = nullptr);

    bool isEditMode() const;
    void setEditMode(bool value);
    void armNewContainerDrawing();
    void setToolMode(ToolMode mode);
    ToolMode toolMode() const;

    void setContainers(const QVector<Models::DockContainer>& containers);
    DockContainerWidget* addContainer(const Models::DockContainer& container);
    void removeContainer(const QUuid& id);
    DockContainerWidget* containerWidget(const QUuid& id) const;
    void refreshContainerDisplay();

signals:
    void newContainerDrawn(const QRect& rect);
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

private:
    void clearContainers();
    void applyDefaultCursor();

    DrawingService* drawingService;
    bool editMode = false;
    ToolMode currentToolMode = ToolMode::None;
    QRect previewRect;
    QHash<QUuid, DockContainerWidget*> widgetsById;
};
