#pragma once

#include <QDialog>

class QListWidget;
class QCheckBox;
class QDoubleSpinBox;
class QShowEvent;
class QLabel;

class SettingsWindowDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SettingsWindowDialog(QWidget* parent = nullptr);

protected:
    void showEvent(QShowEvent* event) override;

signals:
    void settingsChanged();

private:
    void loadSettings();
    void saveSettings();

    QListWidget* navList = nullptr;
    QCheckBox* showFileNameCheck = nullptr;
    QCheckBox* showAppNameCheck = nullptr;
    QDoubleSpinBox* dockHoverStaySecondsSpin = nullptr;
    QDoubleSpinBox* containerIconSizeSpin = nullptr;
};
