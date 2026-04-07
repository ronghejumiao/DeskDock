#pragma once

#include <QObject>
#include <QPoint>
#include <QRect>

class DrawingService : public QObject
{
    Q_OBJECT

public:
    explicit DrawingService(QObject* parent = nullptr);

    bool isEditMode() const;
    void setEditMode(bool value);

    bool isDrawing() const;

    void reset();

    void handleMouseDown(const QPoint& position);
    void handleMouseMove(const QPoint& position);
    void handleMouseUp(const QPoint& position);

signals:
    void drawingStarted(const QPoint& start);
    void drawingUpdated(const QRect& rect);
    void drawingCompleted(const QRect& rect);
    void drawingEnded();

private:
    bool editMode = false;
    bool drawing = false;
    QPoint startPoint;
    QRect currentRect;
};

