#pragma once

#include "Models/DockContainer.h"
#include <QDialog>

class QComboBox;
class QLabel;
class QSlider;
class QPushButton;

class WidgetContainerEditDialog : public QDialog
{
    Q_OBJECT

public:
    explicit WidgetContainerEditDialog(QWidget* parent = nullptr);

    void setContainer(const Models::DockContainer& container);
    Models::DockContainer container() const;

signals:
    void livePreviewChanged(const Models::DockContainer& container);

private:
    void refreshUiFromContainer();
    void applyUiToContainer(bool emitLive);
    void refreshDockVisibility();

    Models::DockContainer current;

    QComboBox* modeCombo = nullptr;
    QComboBox* dockSideCombo = nullptr;
    QLabel* opacityLabel = nullptr;
    QSlider* opacitySlider = nullptr;
    QPushButton* cancelButton = nullptr;
    QPushButton* saveButton = nullptr;
};

