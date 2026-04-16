#include "DeskDock.h"
#include "Controls/ButtonContainerWidget.h"
#include "Controls/ButtonOverlayController.h"
#include "Controls/DesktopCanvasWidget.h"
#include "Controls/ConfigurationMaskWidget.h"
#include "Controls/DockContainerWidget.h"
#include "Controls/NowPlayingPartsPanelDialog.h"
#include "Controls/WidgetPickerDialog.h"
#include "Controls/WidgetContainerEditDialog.h"
#include "Controls/SettingsWindowDialog.h"
#include "Widgets/NowPlayingComposableWidget.h"
#include "Data/AppDatabase.h"
#include "Data/ContainerItemRepository.h"
#include "Data/DockContainerRepository.h"
#include "Data/LaunchItemRepository.h"
#include "Data/WidgetRepository.h"
#include "Models/ContainerItem.h"
#include "Models/Widget.h"
#include "Services/ConfigurationService.h"
#include "Services/ContainerManagerService.h"
#include "Services/DockContainerService.h"
#include "Services/AppDiscoveryService.h"
#include "Services/TempDesktopAreaService.h"
#include "Services/WindowPositionService.h"
#include "Utils/Win32Helper.h"
#include <QMenuBar>
#include <QStatusBar>
#include <QToolBar>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QWidget>
#include <QApplication>
#include <QGuiApplication>
#include <QFileDialog>
#include <QScreen>
#include <QTimer>
#include <QFileInfo>
#include <QDir>
#include <QSettings>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <memory>
#include <optional>

namespace
{
    const QUuid kTempDesktopAreaContainerId(QStringLiteral("{0C2D2F0F-7D8D-4A8E-9B18-93C0B31A9D7A}"));

    QPoint calculatePartsPanelPosition(const QRect& containerRect,
                                       const QSize& panelSize,
                                       const QRect& screenBounds,
                                       int margin)
    {
        const QRect inner = screenBounds.adjusted(margin, margin, -margin, -margin);
        const int rightSpace = qMax(0, inner.right() - containerRect.right() - margin);
        const int leftSpace = qMax(0, containerRect.left() - inner.left() - margin);
        const int bottomSpace = qMax(0, inner.bottom() - containerRect.bottom() - margin);
        const int topSpace = qMax(0, containerRect.top() - inner.top() - margin);

        struct Candidate
        {
            QPoint pos;
            int score = -1;
        };

        auto clampY = [&](int y)
        {
            return qBound(inner.top(), y, qMax(inner.top(), inner.bottom() - panelSize.height() + 1));
        };
        auto clampX = [&](int x)
        {
            return qBound(inner.left(), x, qMax(inner.left(), inner.right() - panelSize.width() + 1));
        };

        QVector<Candidate> candidates;

        if (rightSpace >= panelSize.width())
        {
            candidates.push_back({
                QPoint(containerRect.right() + margin, clampY(containerRect.center().y() - panelSize.height() / 2)),
                rightSpace
            });
        }
        if (leftSpace >= panelSize.width())
        {
            candidates.push_back({
                QPoint(containerRect.left() - panelSize.width() - margin, clampY(containerRect.center().y() - panelSize.height() / 2)),
                leftSpace
            });
        }
        if (bottomSpace >= panelSize.height())
        {
            candidates.push_back({
                QPoint(clampX(containerRect.center().x() - panelSize.width() / 2), containerRect.bottom() + margin),
                bottomSpace
            });
        }
        if (topSpace >= panelSize.height())
        {
            candidates.push_back({
                QPoint(clampX(containerRect.center().x() - panelSize.width() / 2), containerRect.top() - panelSize.height() - margin),
                topSpace
            });
        }

        if (!candidates.isEmpty())
        {
            Candidate best = candidates.first();
            for (const auto& candidate : candidates)
            {
                if (candidate.score > best.score)
                    best = candidate;
            }
            return best.pos;
        }

        return WindowPositionService::calculateBestWindowPosition(containerRect, panelSize, screenBounds, margin);
    }
}

DeskDock::DeskDock(QWidget* parent)
    : QMainWindow(parent)
    , desktopRoot(nullptr)
    , buttonOverlay(nullptr)
    , canvas(nullptr)
    , keepAliveTimer(nullptr)
    , containerManagerService(nullptr)
    , configurationService(nullptr)
    , editMode(false)
{
    ui.setupUi(this);

    hide();

    desktopRoot = new QWidget(nullptr);
    desktopRoot->setAttribute(Qt::WA_NativeWindow, true);
    desktopRoot->setAttribute(Qt::WA_StyledBackground, true);
    desktopRoot->setAttribute(Qt::WA_TranslucentBackground, true);
    desktopRoot->setStyleSheet("background-color: rgba(0, 0, 0, 0);");

    auto rootLayout = new QGridLayout(desktopRoot);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    canvas = new DesktopCanvasWidget(desktopRoot);
    rootLayout->addWidget(canvas, 0, 0);
    rootLayout->setRowStretch(0, 1);
    rootLayout->setColumnStretch(0, 1);

    buttonOverlay = new ButtonOverlayController(desktopRoot, rootLayout, this);
    auto* buttonContainer = buttonOverlay->buttonContainer();

    connect(buttonContainer, &ButtonContainerWidget::exitClicked, qApp, &QCoreApplication::quit);
    connect(buttonContainer, &ButtonContainerWidget::editModeChanged, this, [this](bool value)
    {
        editMode = value;
        if (editMode)
            cancelIconTransfer();
        if (canvas)
            canvas->setEditMode(editMode);
        if (configurationService)
        {
            if (editMode)
                configurationService->warmupDiscoveryAsync();
            else
                configurationService->resetDiscoveryCache();
        }
    });
    connect(buttonContainer, &ButtonContainerWidget::settingsClicked, this, [this]()
    {
        if (!settingsDialog)
        {
            settingsDialog = new SettingsWindowDialog(this);
            connect(settingsDialog, &SettingsWindowDialog::settingsChanged, this, [this]()
            {
                if (canvas)
                    canvas->refreshContainerDisplay();
                refreshTempDesktopArea();
            });
            connect(settingsDialog, &SettingsWindowDialog::exportLayoutRequested, this, [this]()
            {
                const QString chosen = QFileDialog::getSaveFileName(
                    canvas ? static_cast<QWidget*>(canvas) : static_cast<QWidget*>(this),
                    QStringLiteral("导出布局"),
                    QString(),
                    QStringLiteral("DeskDock Layout (*.deskdock.json);;JSON (*.json)"));
                if (chosen.trimmed().isEmpty())
                    return;

                QSettings settings(QStringLiteral("EdgeDock"), QStringLiteral("DeskDock"));

                QJsonObject root;
                root.insert(QStringLiteral("schemaVersion"), 1);
                root.insert(QStringLiteral("exportedAtUtc"), QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs));

                QJsonObject settingsObj;
                settingsObj.insert(QStringLiteral("display/show_file_name"), settings.value(QStringLiteral("display/show_file_name"), true).toBool());
                settingsObj.insert(QStringLiteral("display/show_app_name"), settings.value(QStringLiteral("display/show_app_name"), false).toBool());
                settingsObj.insert(QStringLiteral("dock/hover_stay_seconds"), settings.value(QStringLiteral("dock/hover_stay_seconds"), 2.0).toDouble());
                settingsObj.insert(QStringLiteral("container/icon_size"), settings.value(QStringLiteral("container/icon_size"), 48).toInt());
                settingsObj.insert(QStringLiteral("container/icon_spacing_x"), settings.value(QStringLiteral("container/icon_spacing_x"), 0).toInt());
                settingsObj.insert(QStringLiteral("container/icon_spacing_y"), settings.value(QStringLiteral("container/icon_spacing_y"), 0).toInt());
                settingsObj.insert(QStringLiteral("temp_area/enabled"), settings.value(QStringLiteral("temp_area/enabled"), true).toBool());
                root.insert(QStringLiteral("settings"), settingsObj);

                DockContainerRepository containersRepo(AppDatabase::database());
                ContainerItemRepository itemsRepo(AppDatabase::database());
                LaunchItemRepository launchRepo(AppDatabase::database());

                const auto containers = containersRepo.getAll();
                QJsonArray containersArr;

                for (const auto& c : containers)
                {
                    QJsonObject co;
                    co.insert(QStringLiteral("id"), c.id.toString(QUuid::WithoutBraces));
                    co.insert(QStringLiteral("name"), c.name);
                    co.insert(QStringLiteral("description"), c.description);
                    co.insert(QStringLiteral("x"), c.positionX);
                    co.insert(QStringLiteral("y"), c.positionY);
                    co.insert(QStringLiteral("width"), c.width);
                    co.insert(QStringLiteral("height"), c.height);
                    co.insert(QStringLiteral("mode"), int(c.mode));
                    co.insert(QStringLiteral("zIndex"), c.zIndex);
                    co.insert(QStringLiteral("createdAtUtc"), c.createdAt.toUTC().toString(Qt::ISODateWithMs));
                    co.insert(QStringLiteral("updatedAtUtc"), c.updatedAt.toUTC().toString(Qt::ISODateWithMs));
                    if (c.dockSide.has_value())
                        co.insert(QStringLiteral("dockSide"), int(*c.dockSide));
                    if (c.id == kTempDesktopAreaContainerId)
                        co.insert(QStringLiteral("isTempDesktopArea"), true);

                    QJsonArray itemArr;
                    if (c.id != kTempDesktopAreaContainerId)
                    {
                        const auto links = itemsRepo.getByContainerId(c.id);
                        for (const auto& link : links)
                        {
                            QJsonObject io;
                            io.insert(QStringLiteral("containerItemId"), link.id.toString(QUuid::WithoutBraces));
                            io.insert(QStringLiteral("launchItemId"), link.launchItemId.toString(QUuid::WithoutBraces));
                            io.insert(QStringLiteral("displayOrder"), link.displayOrder);
                            if (link.positionX.has_value())
                                io.insert(QStringLiteral("positionX"), *link.positionX);
                            if (link.positionY.has_value())
                                io.insert(QStringLiteral("positionY"), *link.positionY);
                            if (!link.customName.isEmpty())
                                io.insert(QStringLiteral("customName"), link.customName);
                            if (!link.customIcon.isEmpty())
                                io.insert(QStringLiteral("customIcon"), link.customIcon);
                            io.insert(QStringLiteral("isPinned"), link.isPinned);
                            io.insert(QStringLiteral("createdAtUtc"), link.createdAt.toUTC().toString(Qt::ISODateWithMs));

                            auto li = launchRepo.getById(link.launchItemId);
                            if (li.has_value())
                            {
                                QJsonObject lo;
                                lo.insert(QStringLiteral("id"), li->id.toString(QUuid::WithoutBraces));
                                lo.insert(QStringLiteral("name"), li->name);
                                lo.insert(QStringLiteral("filePath"), li->filePath);
                                lo.insert(QStringLiteral("arguments"), li->arguments);
                                lo.insert(QStringLiteral("workingDirectory"), li->workingDirectory);
                                lo.insert(QStringLiteral("iconPath"), li->iconPath);
                                lo.insert(QStringLiteral("createdAtUtc"), li->createdAt.toUTC().toString(Qt::ISODateWithMs));
                                lo.insert(QStringLiteral("updatedAtUtc"), li->updatedAt.toUTC().toString(Qt::ISODateWithMs));
                                io.insert(QStringLiteral("launchItem"), lo);
                            }

                            itemArr.append(io);
                        }
                    }
                    co.insert(QStringLiteral("items"), itemArr);
                    containersArr.append(co);
                }

                root.insert(QStringLiteral("containers"), containersArr);

                QSaveFile out(chosen);
                if (!out.open(QIODevice::WriteOnly))
                    return;
                out.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
                out.commit();
            });
        }
        settingsDialog->show();
        settingsDialog->raise();
        settingsDialog->activateWindow();
    });
    connect(buttonContainer, &ButtonContainerWidget::addContainerToggled, this, [this](bool checked)
    {
        if (canvas)
            canvas->setToolMode(checked ? DesktopCanvasWidget::ToolMode::AddContainer : DesktopCanvasWidget::ToolMode::None);
    });
    connect(buttonContainer, &ButtonContainerWidget::addWidgetClicked, this, [this]()
    {
        if (!widgetPickerDialog)
        {
            widgetPickerDialog = new WidgetPickerDialog(this);
            connect(widgetPickerDialog, &QDialog::accepted, this, [this]()
            {
                const QString typeId = widgetPickerDialog ? widgetPickerDialog->selectedTypeId() : QString();
                if (typeId != QStringLiteral("now_playing"))
                    return;

                beginWidgetAddFlow(typeId);
            });
        }

        widgetPickerDialog->show();
        widgetPickerDialog->raise();
        widgetPickerDialog->activateWindow();
    });

    keepAliveTimer = new QTimer(this);
    keepAliveTimer->setInterval(250);
    connect(keepAliveTimer, &QTimer::timeout, this, [this]()
    {
        if (buttonOverlay && buttonOverlay->isAnimating())
            return;
        if (desktopRoot)
            Win32Helper::ensureAttachedWindowVisible(desktopRoot->winId());
    });
    keepAliveTimer->start();

    AppDatabase::ensureInitialized();
    DockContainerRepository containerRepo(AppDatabase::database());
    DockContainerService containerService(std::move(containerRepo));
    containerManagerService = new ContainerManagerService(std::move(containerService), this);

    configurationService = new ConfigurationService(canvas, this);
    tempDesktopAreaService = new TempDesktopAreaService(this);

    connect(tempDesktopAreaService, &TempDesktopAreaService::itemsChanged, this, [this](const QVector<Models::LaunchItem>& items)
    {
        if (!canvas)
            return;
        if (auto* w = canvas->containerWidget(kTempDesktopAreaContainerId))
            w->setLaunchItems(items);
    });

    connect(canvas, &DesktopCanvasWidget::tempLaunchItemDismissRequested, this, [this](const QUuid& containerId, const QString& filePath)
    {
        if (!tempDesktopAreaService)
            return;
        if (containerId != kTempDesktopAreaContainerId)
            return;
        tempDesktopAreaService->dismissItem(filePath);
    });

    connect(
        canvas,
        &DesktopCanvasWidget::iconTransferRequested,
        this,
        [this](const QUuid& sourceContainerId,
               const QUuid& sourceContainerItemId,
               const QUuid& launchItemId,
               const QString& filePath,
               const QString& arguments,
               const QString& workingDirectory,
               const QString& displayName,
               bool copy)
        {
            beginIconTransfer(copy, sourceContainerId, sourceContainerItemId, launchItemId, filePath, arguments, workingDirectory, displayName);
        });

    connect(canvas, &DesktopCanvasWidget::containerClicked, this, [this](const QUuid& id)
    {
        if (iconTransferMode == IconTransferMode::None)
            return;
        completeIconTransfer(id);
    });

    auto candidateScore = [](const Models::LaunchCandidate& candidate) -> int
    {
        int score = 0;
        if (!candidate.iconData.isEmpty() || !candidate.iconPath.trimmed().isEmpty())
            score += 100;
        if (!candidate.filePath.startsWith(QStringLiteral("shell:AppsFolder\\"), Qt::CaseInsensitive))
            score += 60;

        switch (candidate.source)
        {
            case Models::LaunchSource::DesktopShortcut:
                score += 40;
                break;
            case Models::LaunchSource::StartMenu:
                score += 30;
                break;
            case Models::LaunchSource::RegistryAppPaths:
                score += 20;
                break;
            case Models::LaunchSource::RegistryUninstall:
                score += 10;
                break;
            case Models::LaunchSource::UwpAppsFolder:
                score += 0;
                break;
            case Models::LaunchSource::ShellPlace:
                score += 35;
                break;
        }

        return score;
    };

    auto preferredCandidatesByName = std::make_shared<QHash<QString, Models::LaunchCandidate>>();
    auto ensurePreferredCandidates = [preferredCandidatesByName, candidateScore]()
    {
        if (!preferredCandidatesByName->isEmpty())
            return;

        AppDiscoveryService discovery;
        const auto allCandidates = discovery.discoverAll();
        for (const auto& candidate : allCandidates)
        {
            const QString nameKey = candidate.name.trimmed().toLower();
            if (nameKey.isEmpty())
                continue;

            if (!preferredCandidatesByName->contains(nameKey) ||
                candidateScore(candidate) > candidateScore(preferredCandidatesByName->value(nameKey)))
            {
                preferredCandidatesByName->insert(nameKey, candidate);
            }
        }
    };

    auto normalizeLaunchItem = [ensurePreferredCandidates, preferredCandidatesByName](Models::LaunchItem item) -> Models::LaunchItem
    {
        const QString nameKey = item.name.trimmed().toLower();
        if (nameKey.isEmpty())
            return item;

        auto isSuspiciousLoaderExe = [](const QString& absolutePath) -> bool
        {
            const QString base = QFileInfo(absolutePath.trimmed()).fileName().trimmed().toLower();
            if (base.isEmpty())
                return false;
            if (base == QStringLiteral("neacloader.exe"))
                return true;
            if (base.contains(QStringLiteral("anticheat")))
                return true;
            if (base.endsWith(QStringLiteral("loader.exe")))
                return true;
            return false;
        };

        auto cleanIconPath = [](QString p) -> QString
        {
            p = p.trimmed();
            if (p.size() >= 2 && p.startsWith('"') && p.endsWith('"'))
                p = p.mid(1, p.size() - 2);

            // Support "path,index" form.
            const int comma = p.lastIndexOf(',');
            if (comma > 0)
            {
                bool ok = false;
                p.mid(comma + 1).trimmed().toInt(&ok);
                if (ok)
                    p = p.left(comma).trimmed();
            }
            return p;
        };

        const bool isShellAppsFolder = item.filePath.startsWith(QStringLiteral("shell:AppsFolder\\"), Qt::CaseInsensitive);
        const bool localTargetExists = QFileInfo(item.filePath.trimmed()).exists();
        const bool missingIcon = item.iconPath.trimmed().isEmpty() && item.iconData.isEmpty();
        const bool suspiciousLoader = localTargetExists && isSuspiciousLoaderExe(item.filePath);

        // Treat the generic Steam icon as "missing" so we can prefer per-game artwork from Steam's librarycache.
        const QString fpLower = item.filePath.trimmed().toLower();
        const QString argsLower = item.arguments.trimmed().toLower();
        const bool looksLikeSteamLaunch =
            fpLower.startsWith(QStringLiteral("steam://")) ||
            argsLower.contains(QStringLiteral("-applaunch")) ||
            fpLower.endsWith(QStringLiteral("\\steam.exe")) ||
            fpLower.endsWith(QStringLiteral("/steam.exe"));
        const QString iconPathCleanLower = cleanIconPath(item.iconPath).toLower();
        const bool iconIsSteamExe = !iconPathCleanLower.isEmpty() && (QFileInfo(iconPathCleanLower).fileName() == QStringLiteral("steam.exe"));
        const bool treatSteamIconAsMissing = looksLikeSteamLaunch && item.iconData.isEmpty() && iconIsSteamExe;

        if (!isShellAppsFolder && localTargetExists && !missingIcon && !treatSteamIconAsMissing && !suspiciousLoader)
            return item;

        ensurePreferredCandidates();
        if (!preferredCandidatesByName->contains(nameKey))
            return item;

        const auto preferred = preferredCandidatesByName->value(nameKey);
        if (preferred.filePath.trimmed().isEmpty())
            return item;

        item.filePath = preferred.filePath.trimmed();
        item.arguments = preferred.arguments.trimmed();
        item.workingDirectory = preferred.workingDirectory.trimmed();
        item.iconPath = preferred.iconPath.trimmed();
        item.iconData = preferred.iconData;
        return item;
    };

    struct ContainerLaunchView
    {
        QVector<Models::LaunchItem> items;
        QVector<QUuid> containerItemIds;
    };

    auto loadLaunchItemsForContainer = [normalizeLaunchItem](const QUuid& containerId) -> ContainerLaunchView
    {
        ContainerLaunchView out;
        if (containerId == kTempDesktopAreaContainerId)
        {
            // Temp area should never persist app entries; it is driven by TempDesktopAreaService at runtime.
            return out;
        }
        ContainerItemRepository containerItemsRepo(AppDatabase::database());
        LaunchItemRepository launchRepo(AppDatabase::database());

        const auto links = containerItemsRepo.getByContainerId(containerId);
        out.items.reserve(links.size());
        out.containerItemIds.reserve(links.size());
        for (const auto& link : links)
        {
            auto launch = launchRepo.getById(link.launchItemId);
            if (!launch.has_value())
                continue;

            Models::LaunchItem item = *launch;
            if (!link.customName.isEmpty())
                item.name = link.customName;
            if (!link.customIcon.isEmpty())
            {
                item.iconPath = link.customIcon;
                // Custom icon should override any embedded bytes (e.g. Steam cached art).
                item.iconData.clear();
            }
            item = normalizeLaunchItem(std::move(item));
            out.items.push_back(std::move(item));
            out.containerItemIds.push_back(link.id);
        }

        return out;
    };

    auto setContainerContextMenuSuppressed = [this](const QUuid& containerId, bool suppressed)
    {
        if (!canvas || containerId.isNull())
            return;
        if (auto* w = canvas->containerWidget(containerId))
            w->setContextMenuSuppressed(suppressed);
    };

    connect(configurationService, &ConfigurationService::configurationCancelled, this, [this, loadLaunchItemsForContainer, setContainerContextMenuSuppressed]()
    {
        if (configuringId.isNull() || !canvas)
            return;

        setContainerContextMenuSuppressed(configuringId, false);

        if (containersById.contains(configuringId))
        {
            const Models::DockContainer original = containersById.value(configuringId);
            if (auto* w = canvas->containerWidget(configuringId))
            {
                const auto launchView = loadLaunchItemsForContainer(configuringId);
                w->setContainer(original);
                w->setGeometry(original.positionX, original.positionY, original.width, original.height);
                w->setLaunchItems(launchView.items, launchView.containerItemIds);
            }
        }
        else
        {
            canvas->removeContainer(configuringId);
        }

        configuringId = QUuid();
    });
    connect(
        configurationService,
        &ConfigurationService::previewLaunchItemsChanged,
        this,
        [this](const QUuid& containerId, const QVector<Models::LaunchItem>& items)
        {
            if (!canvas)
                return;
            if (auto* w = canvas->containerWidget(containerId))
                w->setLaunchItems(items);
        });

    connect(configurationService, &ConfigurationService::configurationCompleted, this, [this, loadLaunchItemsForContainer, normalizeLaunchItem, setContainerContextMenuSuppressed](const Models::DockContainer& container, const QVector<Models::LaunchItem>& pendingLaunchItems)
    {
        if (!containerManagerService)
            return;

        setContainerContextMenuSuppressed(container.id, false);

        Models::DockContainer updated = container;
        if (!updated.createdAt.isValid())
            updated.createdAt = QDateTime::currentDateTimeUtc();
        updated.updatedAt = QDateTime::currentDateTimeUtc();

        if (canvas && updated.mode == Models::ContainerMode::Dock && updated.dockSide.has_value())
        {
            QRect localRect(qRound(updated.positionX), qRound(updated.positionY), qRound(updated.width), qRound(updated.height));
            QPoint surfaceTopLeft = canvas->mapToGlobal(QPoint(0, 0));
            QRect globalRect(localRect.topLeft() + surfaceTopLeft, localRect.size());

            QScreen* screen = QGuiApplication::screenAt(globalRect.center());
            if (!screen)
                screen = QGuiApplication::primaryScreen();
            QRect bounds = screen ? screen->availableGeometry() : QRect(0, 0, 1920, 1080);

            QRect snapped = globalRect;
            switch (*updated.dockSide)
            {
                case Models::DockSide::Left:
                    snapped.moveLeft(bounds.left());
                    break;
                case Models::DockSide::Right:
                    snapped.moveLeft(bounds.right() - snapped.width() + 1);
                    break;
                case Models::DockSide::Top:
                    snapped.moveTop(bounds.top());
                    break;
                case Models::DockSide::Bottom:
                    snapped.moveTop(bounds.bottom() - snapped.height() + 1);
                    break;
            }

            if (snapped.height() <= bounds.height())
            {
                if (snapped.top() < bounds.top())
                    snapped.moveTop(bounds.top());
                if (snapped.bottom() > bounds.bottom())
                    snapped.moveBottom(bounds.bottom());
            }
            if (snapped.width() <= bounds.width())
            {
                if (snapped.left() < bounds.left())
                    snapped.moveLeft(bounds.left());
                if (snapped.right() > bounds.right())
                    snapped.moveRight(bounds.right());
            }

            QPoint snappedLocalTopLeft = canvas->mapFromGlobal(snapped.topLeft());
            updated.positionX = snappedLocalTopLeft.x();
            updated.positionY = snappedLocalTopLeft.y();
        }

        if (!containerManagerService->createOrUpdateContainer(updated))
            return;

        if (!pendingLaunchItems.isEmpty())
        {
            LaunchItemRepository launchRepo(AppDatabase::database());
            ContainerItemRepository containerItemsRepo(AppDatabase::database());

            int maxOrder = -1;
            const auto existingLinks = containerItemsRepo.getByContainerId(updated.id);
            for (const auto& link : existingLinks)
                maxOrder = qMax(maxOrder, link.displayOrder);

            int nextOrder = maxOrder + 1;
            for (const auto& li : pendingLaunchItems)
            {
                Models::LaunchItem item = normalizeLaunchItem(li);
                if (item.id.isNull())
                    item.id = QUuid::createUuid();
                if (!item.createdAt.isValid())
                    item.createdAt = QDateTime::currentDateTimeUtc();
                item.updatedAt = QDateTime::currentDateTimeUtc();

                if (!launchRepo.upsert(item))
                    continue;

                Models::ContainerItem link;
                link.id = QUuid::createUuid();
                link.containerId = updated.id;
                link.launchItemId = item.id;
                link.displayOrder = nextOrder++;
                link.createdAt = QDateTime::currentDateTimeUtc();
                containerItemsRepo.upsert(link);
            }
        }

        containersById.insert(updated.id, updated);
        if (canvas)
        {
            if (auto* w = canvas->containerWidget(updated.id))
            {
                const auto launchView = loadLaunchItemsForContainer(updated.id);
                w->setContainer(updated);
                w->setGeometry(updated.positionX, updated.positionY, updated.width, updated.height);
                w->setLaunchItems(launchView.items, launchView.containerItemIds);
            }
        }

        configuringId = QUuid();
        if (canvas)
            canvas->setEditMode(editMode);
    });

    connect(canvas, &DesktopCanvasWidget::newContainerDrawn, this, [this](const QRect& rect)
    {
        if (!canvas || !configurationService || configurationService->isConfiguring())
            return;

        if (!pendingWidgetAddTypeId.isEmpty())
        {
            if (pendingWidgetAddTypeId != QStringLiteral("now_playing"))
            {
                endWidgetAddFlow();
                return;
            }

            if (!containerManagerService)
            {
                endWidgetAddFlow();
                return;
            }

            int maxZ = 0;
            for (auto it = containersById.constBegin(); it != containersById.constEnd(); ++it)
                maxZ = qMax(maxZ, it.value().zIndex);

            Models::DockContainer c;
            c.id = QUuid::createUuid();
            c.name = QStringLiteral("正在播放");
            c.description = QStringLiteral("Now Playing");
            c.mode = Models::ContainerMode::Hover;
            c.dockSide.reset();
            c.zIndex = maxZ + 1;
            c.backgroundColor.clear();
            c.opacity = 0.9;
            c.isVisible = true;
            c.createdAt = QDateTime::currentDateTimeUtc();
            c.updatedAt = c.createdAt;
            c.width = rect.width();
            c.height = rect.height();
            c.positionX = rect.x();
            c.positionY = rect.y();

            if (!containerManagerService->createOrUpdateContainer(c))
            {
                endWidgetAddFlow();
                return;
            }

            containersById.insert(c.id, c);
            auto* w = canvas->addContainer(c);
            if (!w)
            {
                endWidgetAddFlow();
                return;
            }
            w->raise();

            Models::Widget widget;
            widget.id = QUuid::createUuid();
            widget.widgetType = QStringLiteral("now_playing");
            widget.name = QStringLiteral("正在播放");
            widget.configuration = NowPlayingComposableWidget::defaultConfigurationJson(int(c.width), int(c.height));
            widget.containerId = c.id;
            widget.positionX.reset();
            widget.positionY.reset();
            widget.width = c.width;
            widget.height = c.height;
            widget.isEnabled = true;
            widget.createdAt = QDateTime::currentDateTimeUtc();
            widget.updatedAt = widget.createdAt;

            WidgetRepository widgetRepo(AppDatabase::database());
            if (!widgetRepo.upsert(widget))
            {
                endWidgetAddFlow();
                return;
            }

            auto* np = new NowPlayingComposableWidget(w);
            np->setConfigurationJson(widget.configuration);
            np->start();
            w->setEmbeddedWidget(np);

            openNowPlayingPartsEditor(c.id);
            return;
        }

        Models::DockContainer draft;
        draft.id = QUuid::createUuid();
        draft.name = QString();
        draft.description = QString();
        draft.positionX = rect.x();
        draft.positionY = rect.y();
        draft.width = rect.width();
        draft.height = rect.height();
        draft.mode = Models::ContainerMode::Hover;
        draft.dockSide.reset();
        draft.zIndex = 0;
        draft.createdAt = QDateTime::currentDateTimeUtc();
        draft.updatedAt = draft.createdAt;

        configuringId = draft.id;
        if (auto* draftWidget = canvas->addContainer(draft))
        {
            draftWidget->setContextMenuSuppressed(true);
            draftWidget->raise();
        }
        configurationService->beginConfiguration(draft, rect, {});
    });

    connect(canvas, &DesktopCanvasWidget::containerGeometryChanged, this, [this](const QUuid& id, const QRect& rect)
    {
        if (!configurationService)
            return;
        if (configurationService->isConfiguring() && id == configuringId)
            configurationService->updateDraftGeometry(rect);
    });

    connect(canvas, &DesktopCanvasWidget::containerInteractionFinished, this, [this](const QUuid& id, const QRect& rect)
    {
        if (!containerManagerService)
            return;

        if (configurationService && configurationService->isConfiguring() && id == configuringId)
            return;

        if (!containersById.contains(id))
            return;

        Models::DockContainer updated = containersById.value(id);
        updated.positionX = rect.x();
        updated.positionY = rect.y();
        updated.width = rect.width();
        updated.height = rect.height();
        updated.updatedAt = QDateTime::currentDateTimeUtc();
        if (containerManagerService->createOrUpdateContainer(updated))
            containersById.insert(id, updated);
    });

    connect(canvas, &DesktopCanvasWidget::editRequested, this, [this, loadLaunchItemsForContainer](const QUuid& id)
    {
        if (!canvas)
            return;
        if (id == kTempDesktopAreaContainerId)
            return;
        if (!containersById.contains(id))
            return;

        if (auto* w = canvas->containerWidget(id))
        {
            if (w->hasEmbeddedWidget())
            {
                WidgetRepository widgetRepo(AppDatabase::database());
                const auto widgets = widgetRepo.getByContainerId(id);
                for (const auto& wg : widgets)
                {
                    if (!wg.isEnabled)
                        continue;
                    if (wg.widgetType == QStringLiteral("now_playing"))
                    {
                        openNowPlayingPartsEditor(id);
                        return;
                    }
                }

                if (!configurationService || configurationService->isConfiguring())
                    return;
                configuringId = id;
                const Models::DockContainer container = containersById.value(id);
                QRect rect(container.positionX, container.positionY, container.width, container.height);
                rect = w->geometry();
                w->setContextMenuSuppressed(true);
                configurationService->beginConfiguration(container, rect, {}, false);
                return;
            }
        }

        if (!configurationService || configurationService->isConfiguring())
            return;

        configuringId = id;
        const Models::DockContainer container = containersById.value(id);
        if (auto* w = canvas->containerWidget(id))
        {
            w->setContextMenuSuppressed(true);
            w->raise();
        }
        QRect rect(container.positionX, container.positionY, container.width, container.height);
        if (auto* w = canvas->containerWidget(id))
            rect = w->geometry();
        configurationService->beginConfiguration(container, rect, loadLaunchItemsForContainer(id).items);
    });

    connect(canvas, &DesktopCanvasWidget::deleteRequested, this, [this](const QUuid& id)
    {
        if (!containerManagerService || !canvas)
            return;
        if (id == kTempDesktopAreaContainerId)
            return;
        containerManagerService->deleteContainer(id);
        canvas->removeContainer(id);
        containersById.remove(id);
    });

    connect(canvas, &DesktopCanvasWidget::launchItemDeleteRequested, this, [this, loadLaunchItemsForContainer](const QUuid& containerId, const QUuid& containerItemId)
    {
        if (!canvas || containerId.isNull() || containerItemId.isNull())
            return;

        ContainerItemRepository containerItemsRepo(AppDatabase::database());
        if (!containerItemsRepo.remove(containerItemId))
            return;

        if (auto* w = canvas->containerWidget(containerId))
        {
            const auto launchView = loadLaunchItemsForContainer(containerId);
            w->setLaunchItems(launchView.items, launchView.containerItemIds);
        }
    });

    connect(canvas, &DesktopCanvasWidget::launchItemChooseCustomIconRequested, this, [this, loadLaunchItemsForContainer](const QUuid& containerId, const QUuid& containerItemId, const QString& suggestedPath)
    {
        if (!canvas || containerId.isNull() || containerItemId.isNull())
            return;

        QString startDir = suggestedPath.trimmed();
        if (startDir.size() >= 2 && startDir.startsWith('"') && startDir.endsWith('"'))
            startDir = startDir.mid(1, startDir.size() - 2);
        if (!startDir.isEmpty())
        {
            QFileInfo fi(startDir);
            if (fi.exists())
                startDir = fi.isDir() ? fi.absoluteFilePath() : fi.absolutePath();
        }

        const QString chosen = QFileDialog::getOpenFileName(
            canvas,
            QStringLiteral("选择图标文件"),
            startDir,
            QStringLiteral("Icons (*.ico *.png *.jpg *.jpeg *.bmp *.exe *.dll);;All files (*.*)"));
        if (chosen.trimmed().isEmpty())
            return;

        ContainerItemRepository containerItemsRepo(AppDatabase::database());
        auto link = containerItemsRepo.getById(containerItemId);
        if (!link.has_value())
            return;

        link->customIcon = QDir::toNativeSeparators(QFileInfo(chosen).absoluteFilePath());
        if (!containerItemsRepo.upsert(*link))
            return;

        if (auto* w = canvas->containerWidget(containerId))
        {
            const auto launchView = loadLaunchItemsForContainer(containerId);
            w->setLaunchItems(launchView.items, launchView.containerItemIds);
        }
    });

    connect(canvas, &DesktopCanvasWidget::launchItemClearCustomIconRequested, this, [this, loadLaunchItemsForContainer](const QUuid& containerId, const QUuid& containerItemId)
    {
        if (!canvas || containerId.isNull() || containerItemId.isNull())
            return;

        ContainerItemRepository containerItemsRepo(AppDatabase::database());
        auto link = containerItemsRepo.getById(containerItemId);
        if (!link.has_value())
            return;

        if (link->customIcon.isEmpty())
            return;

        link->customIcon.clear();
        if (!containerItemsRepo.upsert(*link))
            return;

        if (auto* w = canvas->containerWidget(containerId))
        {
            const auto launchView = loadLaunchItemsForContainer(containerId);
            w->setLaunchItems(launchView.items, launchView.containerItemIds);
        }
    });

    connect(canvas, &DesktopCanvasWidget::launchItemsReordered, this, [this](const QUuid& containerId, const QVector<QUuid>& containerItemIds)
    {
        if (containerId.isNull() || containerId == kTempDesktopAreaContainerId)
            return;
        if (containerItemIds.isEmpty())
            return;

        ContainerItemRepository repo(AppDatabase::database());
        int order = 0;
        for (const auto& id : containerItemIds)
        {
            auto link = repo.getById(id);
            if (!link.has_value())
                continue;
            if (link->containerId != containerId)
                continue;
            link->displayOrder = order++;
            repo.upsert(*link);
        }
    });

    if (canvas && containerManagerService)
    {
        const auto allContainers = containerManagerService->loadContainers();
        for (const auto& c : allContainers)
            containersById.insert(c.id, c);

        // Ensure temp desktop area container exists (persisted) when enabled.
        QSettings settings(QStringLiteral("EdgeDock"), QStringLiteral("DeskDock"));
        const bool tempEnabled = settings.value(QStringLiteral("temp_area/enabled"), true).toBool();
        if (tempEnabled && !containersById.contains(kTempDesktopAreaContainerId))
        {
            Models::DockContainer temp;
            temp.id = kTempDesktopAreaContainerId;
            temp.name = QStringLiteral("临时区域");
            temp.description = QStringLiteral("运行期间新增桌面文件将自动收纳");
            temp.mode = Models::ContainerMode::Dock;
            temp.dockSide = Models::DockSide::Top;
            temp.zIndex = 0;
            temp.backgroundColor.clear();
            temp.opacity = 1.0;
            temp.isVisible = true;
            temp.createdAt = QDateTime::currentDateTimeUtc();
            temp.updatedAt = temp.createdAt;

            QRect bounds(0, 0, 1920, 1080);
            if (auto* screen = QGuiApplication::primaryScreen())
                bounds = screen->availableGeometry();

            const int w = qMin(520, qMax(360, bounds.width() / 3));
            const int h = qMin(240, qMax(180, bounds.height() / 5));

            temp.positionX = 16;
            temp.positionY = 0;
            temp.width = w;
            temp.height = h;

            if (containerManagerService->createOrUpdateContainer(temp))
                containersById.insert(temp.id, temp);
        }

        QVector<Models::DockContainer> containersToShow = allContainers;
        if (tempEnabled && containersById.contains(kTempDesktopAreaContainerId))
        {
            bool present = false;
            for (const auto& c : containersToShow)
            {
                if (c.id == kTempDesktopAreaContainerId)
                {
                    present = true;
                    break;
                }
            }
            if (!present)
                containersToShow.push_back(containersById.value(kTempDesktopAreaContainerId));
        }

        // If temp area is disabled, keep it persisted but don't show it on the canvas.
        if (!tempEnabled)
        {
            QVector<Models::DockContainer> filtered;
            filtered.reserve(containersToShow.size());
            for (const auto& c : containersToShow)
            {
                if (c.id == kTempDesktopAreaContainerId)
                    continue;
                filtered.push_back(c);
            }
            containersToShow = std::move(filtered);
        }

        canvas->setContainers(containersToShow);

        WidgetRepository widgetRepo(AppDatabase::database());
        for (const auto& c : containersToShow)
        {
            if (auto* w = canvas->containerWidget(c.id))
            {
                if (c.id == kTempDesktopAreaContainerId)
                {
                    w->setLaunchItems(tempDesktopAreaService ? tempDesktopAreaService->items() : QVector<Models::LaunchItem>{});
                    continue;
                }

                const auto widgets = widgetRepo.getByContainerId(c.id);
                bool embedded = false;
                for (const auto& wg : widgets)
                {
                    if (!wg.isEnabled)
                        continue;
                    if (wg.widgetType == QStringLiteral("now_playing"))
                    {
                        auto* np = new NowPlayingComposableWidget(w);
                        np->setConfigurationJson(wg.configuration);
                        np->start();
                        w->setEmbeddedWidget(np);
                        embedded = true;
                        break;
                    }
                }
                if (!embedded)
                {
                    const auto launchView = loadLaunchItemsForContainer(c.id);
                    w->setLaunchItems(launchView.items, launchView.containerItemIds);
                }
            }
        }
    }

    QTimer::singleShot(0, this, [this]()
    {
        if (!desktopRoot)
            return;
        Win32Helper::attachWindowToDesktopHost(desktopRoot->winId());
        desktopRoot->show();
        if (buttonOverlay)
        {
            buttonOverlay->raiseAll();
            buttonOverlay->refreshOverlayForScreen();
            QTimer::singleShot(0, this, [this]()
            {
                if (buttonOverlay)
                    buttonOverlay->refreshOverlayForScreen();
            });
        }
        refreshTempDesktopArea();
    });
}

DeskDock::~DeskDock()
{
}

void DeskDock::beginWidgetAddFlow(const QString& widgetTypeId)
{
    pendingWidgetAddTypeId = widgetTypeId.trimmed();
    if (!canvas)
        return;
    canvas->setForceDockCollapsedDockLaunchContainers(true);
    canvas->armNewContainerDrawing();
}

void DeskDock::endWidgetAddFlow()
{
    pendingWidgetAddTypeId.clear();
    if (!canvas)
        return;
    canvas->setForceDockCollapsedDockLaunchContainers(false);
    canvas->setToolMode(DesktopCanvasWidget::ToolMode::None);
}

void DeskDock::openNowPlayingPartsEditor(const QUuid& containerId)
{
    if (!canvas || containerId.isNull())
        return;
    if (!containersById.contains(containerId))
        return;

    auto setContainerContextMenuSuppressed = [this](const QUuid& id, bool suppressed)
    {
        if (!canvas || id.isNull())
            return;
        if (auto* w = canvas->containerWidget(id))
            w->setContextMenuSuppressed(suppressed);
    };

    // Close any previous parts editor session.
    if (partsEditorPanel)
    {
        auto* old = partsEditorPanel;
        partsEditorPanel = nullptr;
        old->blockSignals(true);
        old->hide();
        old->deleteLater();
    }
    if (partsEditorMask)
    {
        auto* old = partsEditorMask;
        partsEditorMask = nullptr;
        old->blockSignals(true);
        old->hide();
        old->deleteLater();
    }
    setContainerContextMenuSuppressed(partsEditorContainerId, false);
    partsEditorContainerId = QUuid();
    partsEditorOriginalJson.clear();

    WidgetRepository widgetRepo(AppDatabase::database());
    const auto widgets = widgetRepo.getByContainerId(containerId);
    std::optional<Models::Widget> nowPlaying;
    for (const auto& w : widgets)
    {
        if (w.isEnabled && w.widgetType == QStringLiteral("now_playing"))
        {
            nowPlaying = w;
            break;
        }
    }
    if (!nowPlaying.has_value())
        return;

    DockContainerWidget* containerWidget = canvas->containerWidget(containerId);
    if (!containerWidget)
        return;

    const QString originalJson = nowPlaying->configuration;
    partsEditorContainerId = containerId;
    partsEditorOriginalJson = originalJson;
    setContainerContextMenuSuppressed(containerId, true);

    NowPlayingComposableWidget* np = nullptr;
    if (containerWidget->hasEmbeddedWidget())
        np = containerWidget->findChild<NowPlayingComposableWidget*>();
    if (!np)
    {
        np = new NowPlayingComposableWidget(containerWidget);
        np->setConfigurationJson(originalJson);
        containerWidget->setEmbeddedWidget(np);
    }

    // Allow interacting with parts while staying in global edit mode.
    containerWidget->setEmbeddedWidgetInteractionOverride(true);
    np->setPartsEditingEnabled(true);
    np->ensurePart(QStringLiteral("transport_controls"));
    np->start();

    // Mask everything except the target container area, like the configuration flow.
    partsEditorMask = new ConfigurationMaskWidget(canvas);
    partsEditorMask->setGeometry(canvas->rect());
    partsEditorMask->setContainerRect(containerWidget->geometry());
    partsEditorMask->setOverlayOpacity(1.0);
    partsEditorMask->show();
    partsEditorMask->raise();

    connect(containerWidget, &DockContainerWidget::containerGeometryChanged, partsEditorMask,
        [this, containerId, containerWidget](const QUuid& id, const QRect&)
    {
        if (!partsEditorMask || id != containerId || !containerWidget)
            return;
        partsEditorMask->setContainerRect(containerWidget->geometry());
    });

    partsEditorPanel = new NowPlayingPartsPanelDialog(np, desktopRoot);

    auto finishSession = [this, containerWidget, np, nowPlaying, widgetRepo]() mutable
    {
        if (!pendingWidgetAddTypeId.isEmpty())
            endWidgetAddFlow();

        // End editing state.
        if (np)
            np->setPartsEditingEnabled(false);
        if (containerWidget)
        {
            containerWidget->setEmbeddedWidgetInteractionOverride(false);
            containerWidget->setContextMenuSuppressed(false);
        }

        if (partsEditorMask)
        {
            partsEditorMask->hide();
            partsEditorMask->deleteLater();
            partsEditorMask = nullptr;
        }
        if (partsEditorPanel)
        {
            partsEditorPanel->deleteLater();
            partsEditorPanel = nullptr;
        }
        partsEditorContainerId = QUuid();
        partsEditorOriginalJson.clear();
    };

    connect(partsEditorMask, &ConfigurationMaskWidget::maskClicked, this, [this]()
    {
        if (partsEditorPanel)
            partsEditorPanel->reject();
    });

    connect(partsEditorPanel, &QDialog::accepted, this, [this, np, nowPlaying, widgetRepo, finishSession]() mutable
    {
        Models::Widget updated = *nowPlaying;
        updated.configuration = np ? np->configurationJson() : partsEditorOriginalJson;
        updated.updatedAt = QDateTime::currentDateTimeUtc();
        widgetRepo.upsert(updated);
        finishSession();
    });

    connect(partsEditorPanel, &QDialog::rejected, this, [this, np, finishSession]() mutable
    {
        if (np)
            np->setConfigurationJson(partsEditorOriginalJson);
        finishSession();
    });

    // Position the panel near the container.
    const QPoint surfaceTopLeft = canvas->mapToGlobal(QPoint(0, 0));
    const QRect containerGlobal(containerWidget->geometry().topLeft() + surfaceTopLeft, containerWidget->geometry().size());
    QScreen* screen = QGuiApplication::screenAt(containerGlobal.center());
    if (!screen)
        screen = QGuiApplication::primaryScreen();
    const QRect bounds = screen ? screen->availableGeometry() : QRect(0, 0, 1920, 1080);
    partsEditorPanel->resize(partsEditorPanel->sizeHint().expandedTo(QSize(320, 260)));
    const QPoint pos = calculatePartsPanelPosition(containerGlobal, partsEditorPanel->size(), bounds, 10);
    partsEditorPanel->move(pos);
    partsEditorPanel->show();
    partsEditorPanel->raise();
    partsEditorPanel->activateWindow();
}

void DeskDock::refreshTempDesktopArea()
{
    if (!canvas || !tempDesktopAreaService || !containerManagerService)
        return;

    QSettings settings(QStringLiteral("EdgeDock"), QStringLiteral("DeskDock"));
    const bool enabled = settings.value(QStringLiteral("temp_area/enabled"), true).toBool();

    if (!enabled)
    {
        if (tempDesktopAreaService->isRunning())
            tempDesktopAreaService->stop();
        canvas->removeContainer(kTempDesktopAreaContainerId);
        return;
    }

    // Ensure persisted container exists.
    if (!containersById.contains(kTempDesktopAreaContainerId))
    {
        Models::DockContainer temp;
        temp.id = kTempDesktopAreaContainerId;
        temp.name = QStringLiteral("临时区域");
        temp.description = QStringLiteral("运行期间新增桌面文件将自动收纳");
        temp.mode = Models::ContainerMode::Dock;
        temp.dockSide = Models::DockSide::Top;
        temp.zIndex = 0;
        temp.backgroundColor.clear();
        temp.opacity = 1.0;
        temp.isVisible = true;
        temp.createdAt = QDateTime::currentDateTimeUtc();
        temp.updatedAt = temp.createdAt;

        QRect bounds(0, 0, 1920, 1080);
        if (auto* screen = QGuiApplication::primaryScreen())
            bounds = screen->availableGeometry();

        const int w = qMin(520, qMax(360, bounds.width() / 3));
        const int h = qMin(240, qMax(180, bounds.height() / 5));

        temp.positionX = 16;
        temp.positionY = 0;
        temp.width = w;
        temp.height = h;

        if (containerManagerService->createOrUpdateContainer(temp))
            containersById.insert(temp.id, temp);
    }

    // Enforce: temp area should not persist app entries.
    ContainerItemRepository itemsRepo(AppDatabase::database());
    itemsRepo.removeByContainerId(kTempDesktopAreaContainerId);

    if (!canvas->containerWidget(kTempDesktopAreaContainerId))
    {
        Models::DockContainer temp = containersById.value(kTempDesktopAreaContainerId);
        if (auto* widget = canvas->addContainer(temp))
        {
            widget->raise();
            widget->setLaunchItems(tempDesktopAreaService->items());
        }
    }

    if (!tempDesktopAreaService->isRunning())
        tempDesktopAreaService->start();
}

void DeskDock::cancelIconTransfer()
{
    iconTransferMode = IconTransferMode::None;
    iconTransferSourceContainerId = QUuid();
    iconTransferSourceContainerItemId = QUuid();
    iconTransferLaunchItemId = QUuid();
    iconTransferFilePath.clear();
    iconTransferArguments.clear();
    iconTransferWorkingDirectory.clear();
    iconTransferDisplayName.clear();

    if (canvas)
    {
        canvas->setPickDestinationModeAll(false);
        canvas->setForceExpandedAll(false);
    }
}

void DeskDock::beginIconTransfer(bool copy,
                                const QUuid& sourceContainerId,
                                const QUuid& sourceContainerItemId,
                                const QUuid& launchItemId,
                                const QString& filePath,
                                const QString& arguments,
                                const QString& workingDirectory,
                                const QString& displayName)
{
    if (!canvas)
        return;

    // Restart transfer if another one is already active.
    if (iconTransferMode != IconTransferMode::None)
        cancelIconTransfer();

    iconTransferMode = copy ? IconTransferMode::Copy : IconTransferMode::Move;
    iconTransferSourceContainerId = sourceContainerId;
    iconTransferSourceContainerItemId = sourceContainerItemId;
    iconTransferLaunchItemId = launchItemId;
    iconTransferFilePath = filePath.trimmed();
    iconTransferArguments = arguments.trimmed();
    iconTransferWorkingDirectory = workingDirectory.trimmed();
    iconTransferDisplayName = displayName.trimmed();

    canvas->setForceExpandedAll(true);
    canvas->setPickDestinationModeAll(true);
}

void DeskDock::completeIconTransfer(const QUuid& destinationContainerId)
{
    if (iconTransferMode == IconTransferMode::None)
        return;

    if (destinationContainerId.isNull())
    {
        cancelIconTransfer();
        return;
    }

    if (destinationContainerId == iconTransferSourceContainerId)
    {
        // Treat clicking the source container as cancel.
        cancelIconTransfer();
        return;
    }

    if (destinationContainerId == kTempDesktopAreaContainerId)
    {
        cancelIconTransfer();
        return;
    }

    // Resolve / create LaunchItem.
    QUuid launchId = iconTransferLaunchItemId;
    if (launchId.isNull())
    {
        Models::LaunchItem li;
        li.id = QUuid::createUuid();
        li.name = iconTransferDisplayName.isEmpty() ? QFileInfo(iconTransferFilePath).completeBaseName() : iconTransferDisplayName;
        li.filePath = iconTransferFilePath;
        li.arguments = iconTransferArguments;
        li.workingDirectory = iconTransferWorkingDirectory;
        li.iconPath.clear();
        li.iconData.clear();
        li.description.clear();
        li.category.clear();
        li.tags.clear();
        li.launchCount = 0;
        li.lastLaunchedAt = QDateTime();
        li.createdAt = QDateTime::currentDateTimeUtc();
        li.updatedAt = li.createdAt;

        LaunchItemRepository launchRepo(AppDatabase::database());
        if (!launchRepo.upsert(li))
        {
            cancelIconTransfer();
            return;
        }
        launchId = li.id;
    }

    ContainerItemRepository containerItemsRepo(AppDatabase::database());

    const auto destLinks = containerItemsRepo.getByContainerId(destinationContainerId);
    int maxOrder = -1;
    bool alreadyThere = false;
    for (const auto& link : destLinks)
    {
        if (link.displayOrder > maxOrder)
            maxOrder = link.displayOrder;
        if (link.launchItemId == launchId)
            alreadyThere = true;
    }

    bool createdLink = false;
    if (!alreadyThere)
    {
        Models::ContainerItem link;
        link.id = QUuid::createUuid();
        link.containerId = destinationContainerId;
        link.launchItemId = launchId;
        link.displayOrder = maxOrder + 1;
        link.createdAt = QDateTime::currentDateTimeUtc();
        createdLink = containerItemsRepo.upsert(link);
    }
    else
    {
        createdLink = true;
    }

    if (!createdLink)
    {
        cancelIconTransfer();
        return;
    }

    // Apply "move" (remove from source) if needed.
    if (iconTransferMode == IconTransferMode::Move)
    {
        if (!iconTransferSourceContainerItemId.isNull())
        {
            containerItemsRepo.remove(iconTransferSourceContainerItemId);
        }
        else if (tempDesktopAreaService && iconTransferSourceContainerId == kTempDesktopAreaContainerId && !iconTransferFilePath.isEmpty())
        {
            tempDesktopAreaService->dismissItem(iconTransferFilePath);
        }
    }

    auto refreshLaunchView = [this](const QUuid& containerId)
    {
        if (!canvas)
            return;
        auto* w = canvas->containerWidget(containerId);
        if (!w)
            return;

        ContainerItemRepository itemsRepo(AppDatabase::database());
        LaunchItemRepository launchRepo(AppDatabase::database());
        const auto links = itemsRepo.getByContainerId(containerId);

        QVector<Models::LaunchItem> items;
        QVector<QUuid> containerItemIds;
        items.reserve(links.size());
        containerItemIds.reserve(links.size());

        for (const auto& link : links)
        {
            auto li = launchRepo.getById(link.launchItemId);
            if (!li.has_value())
                continue;
            Models::LaunchItem item = *li;
            if (!link.customName.isEmpty())
                item.name = link.customName;
            if (!link.customIcon.isEmpty())
            {
                item.iconPath = link.customIcon;
                item.iconData.clear();
            }
            items.push_back(std::move(item));
            containerItemIds.push_back(link.id);
        }

        w->setLaunchItems(items, containerItemIds);
    };

    refreshLaunchView(destinationContainerId);
    if (!iconTransferSourceContainerId.isNull() && iconTransferSourceContainerId != kTempDesktopAreaContainerId)
        refreshLaunchView(iconTransferSourceContainerId);

    cancelIconTransfer();
}
