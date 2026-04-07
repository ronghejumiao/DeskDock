#pragma once

#include <QtWidgets/QMainWindow>
#include "ui_DeskDock.h"
#include "Models/DockContainer.h"
#include <QHash>
#include <QUuid>
class QTimer;
class QWidget;

class ButtonContainerWidget;
class ButtonOverlayController;
class ConfigurationService;
class ContainerManagerService;
class DesktopCanvasWidget;
class SettingsWindowDialog;

class DeskDock : public QMainWindow
{
    Q_OBJECT

public:
    DeskDock(QWidget* parent = nullptr);
    ~DeskDock();

private:
    Ui::DeskDockClass ui;
    QWidget* desktopRoot;
    ButtonOverlayController* buttonOverlay;
    DesktopCanvasWidget* canvas;
    QTimer* keepAliveTimer;
    ContainerManagerService* containerManagerService;
    ConfigurationService* configurationService;
    SettingsWindowDialog* settingsDialog = nullptr;
    bool editMode;
    QUuid configuringId;
    QHash<QUuid, Models::DockContainer> containersById;
};
