#pragma once

#include <QDialog>
#include <QHash>
#include <QString>
#include <QColor>

class QLabel;
class QPushButton;
class QToolButton;
class NowPlayingComposableWidget;
class QSlider;
class QFrame;
class QButtonGroup;

class NowPlayingPartsPanelDialog : public QDialog
{
    Q_OBJECT

public:
    explicit NowPlayingPartsPanelDialog(NowPlayingComposableWidget* targetWidget, QWidget* parent = nullptr);

private:
    void syncUiFromTarget();
    void onTogglePart(const QString& typeId, bool enabled);
    QString typeIdToLabel(const QString& typeId) const;
    void setSelectedTypeId(const QString& typeId);
    void toggleInlineColorPicker(bool forBackground);
    void applyPickedColor(const QColor& rgb, int alpha, bool forBackground);
    void refreshColorButtons();
    void refreshGeometry();

    NowPlayingComposableWidget* target = nullptr;
    QString selectedTypeId;

    QFrame* card = nullptr;
    QLabel* selectedLabel = nullptr;
    QToolButton* bgSwatchButton = nullptr;
    QToolButton* textSwatchButton = nullptr;
    QFrame* inlineColorPicker = nullptr;
    QSlider* alphaSlider = nullptr;
    bool inlinePickerForBackground = true;
    QColor inlinePickerBaseColor;
    QButtonGroup* resizeModeGroup = nullptr;
    QToolButton* scaleResizeButton = nullptr;
    QToolButton* fixedResizeButton = nullptr;

    QPushButton* saveButton = nullptr;
    QPushButton* cancelButton = nullptr;
    QHash<QString, QToolButton*> toggleButtons;
};
