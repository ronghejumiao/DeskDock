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
class TempDesktopAreaService;
class WidgetPickerDialog;
class QDialog;
class WidgetContainerEditDialog;
class ConfigurationMaskWidget;
class NowPlayingPartsPanelDialog;

class DeskDock : public QMainWindow
{
    Q_OBJECT

public:
    DeskDock(QWidget* parent = nullptr);
    ~DeskDock();

private:
    void refreshTempDesktopArea();
    void openNowPlayingPartsEditor(const QUuid& containerId);
    void beginWidgetAddFlow(const QString& widgetTypeId);
    void endWidgetAddFlow();
    void cancelIconTransfer();
    void beginIconTransfer(bool copy,
                           const QUuid& sourceContainerId,
                           const QUuid& sourceContainerItemId,
                           const QUuid& launchItemId,
                           const QString& filePath,
                           const QString& arguments,
                           const QString& workingDirectory,
                           const QString& displayName);
    void completeIconTransfer(const QUuid& destinationContainerId);

    Ui::DeskDockClass ui;
    QWidget* desktopRoot;
    ButtonOverlayController* buttonOverlay;
    DesktopCanvasWidget* canvas;
    QTimer* keepAliveTimer;
    ContainerManagerService* containerManagerService;
    ConfigurationService* configurationService;
    SettingsWindowDialog* settingsDialog = nullptr;
    WidgetPickerDialog* widgetPickerDialog = nullptr;
    WidgetContainerEditDialog* widgetContainerEditDialog = nullptr;
    TempDesktopAreaService* tempDesktopAreaService = nullptr;
    bool editMode;
    QUuid configuringId;
    QHash<QUuid, Models::DockContainer> containersById;
    QString pendingWidgetAddTypeId;
    ConfigurationMaskWidget* partsEditorMask = nullptr;
    NowPlayingPartsPanelDialog* partsEditorPanel = nullptr;
    QUuid partsEditorContainerId;
    QString partsEditorOriginalJson;

    enum class IconTransferMode
    {
        None,
        Move,
        Copy
    };

    IconTransferMode iconTransferMode = IconTransferMode::None;
    QUuid iconTransferSourceContainerId;
    QUuid iconTransferSourceContainerItemId;
    QUuid iconTransferLaunchItemId;
    QString iconTransferFilePath;
    QString iconTransferArguments;
    QString iconTransferWorkingDirectory;
    QString iconTransferDisplayName;
};
