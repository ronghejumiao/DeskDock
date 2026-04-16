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
    void setForceExpandedAll(bool value);
    void setPickDestinationModeAll(bool value);
    void setForceDockCollapsedDockLaunchContainers(bool value);

signals:
    void newContainerDrawn(const QRect& rect);
    void containerGeometryChanged(const QUuid& id, const QRect& rect);
    void containerInteractionFinished(const QUuid& id, const QRect& rect);
    void containerClicked(const QUuid& id);
    void editRequested(const QUuid& id);
    void deleteRequested(const QUuid& id);
    void launchItemDeleteRequested(const QUuid& containerId, const QUuid& containerItemId);
    void tempLaunchItemDismissRequested(const QUuid& containerId, const QString& filePath);
    void launchItemsReordered(const QUuid& containerId, const QVector<QUuid>& containerItemIds);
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
