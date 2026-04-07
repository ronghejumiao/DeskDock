#include "Services/DrawingService.h"

DrawingService::DrawingService(QObject* parent)
    : QObject(parent)
{
}

bool DrawingService::isEditMode() const
{
    return editMode;
}

void DrawingService::setEditMode(bool value)
{
    if (editMode == value)
        return;
    editMode = value;
    if (!editMode)
        reset();
}

bool DrawingService::isDrawing() const
{
    return drawing;
}

void DrawingService::reset()
{
    if (drawing)
    {
        drawing = false;
        emit drawingEnded();
    }
    currentRect = QRect();
}

void DrawingService::handleMouseDown(const QPoint& position)
{
    if (!editMode)
        return;
    if (drawing)
        return;

    drawing = true;
    startPoint = position;
    currentRect = QRect(startPoint, startPoint).normalized();
    emit drawingStarted(startPoint);
    emit drawingUpdated(currentRect);
}

void DrawingService::handleMouseMove(const QPoint& position)
{
    if (!editMode || !drawing)
        return;
    currentRect = QRect(startPoint, position).normalized();
    emit drawingUpdated(currentRect);
}

void DrawingService::handleMouseUp(const QPoint& position)
{
    if (!editMode || !drawing)
        return;

    currentRect = QRect(startPoint, position).normalized();
    emit drawingCompleted(currentRect);
    drawing = false;
    emit drawingEnded();
}

