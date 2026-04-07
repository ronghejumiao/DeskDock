#include "DeskDock.h"
#include "Controls/ButtonContainerWidget.h"
#include "Controls/ButtonOverlayController.h"
#include "Controls/DesktopCanvasWidget.h"
#include "Controls/DockContainerWidget.h"
#include "Controls/SettingsWindowDialog.h"
#include "Data/AppDatabase.h"
#include "Data/ContainerItemRepository.h"
#include "Data/DockContainerRepository.h"
#include "Data/LaunchItemRepository.h"
#include "Services/ConfigurationService.h"
#include "Services/ContainerManagerService.h"
#include "Services/DockContainerService.h"
#include "Services/AppDiscoveryService.h"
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
#include <QScreen>
#include <QTimer>
#include <QFileInfo>
#include <memory>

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
    connect(buttonContainer, &ButtonContainerWidget::editContainerToggled, this, [this](bool checked)
    {
        if (canvas)
            canvas->setToolMode(checked ? DesktopCanvasWidget::ToolMode::EditContainer : DesktopCanvasWidget::ToolMode::None);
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

        const bool isShellAppsFolder = item.filePath.startsWith(QStringLiteral("shell:AppsFolder\\"), Qt::CaseInsensitive);
        const bool localTargetExists = QFileInfo(item.filePath.trimmed()).exists();
        const bool missingIcon = item.iconPath.trimmed().isEmpty() && item.iconData.isEmpty();
        if (!isShellAppsFolder && localTargetExists && !missingIcon)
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
                item.iconPath = link.customIcon;
            item = normalizeLaunchItem(std::move(item));
            out.items.push_back(std::move(item));
            out.containerItemIds.push_back(link.id);
        }

        return out;
    };

    connect(configurationService, &ConfigurationService::configurationCancelled, this, [this, loadLaunchItemsForContainer]()
    {
        if (configuringId.isNull() || !canvas)
            return;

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

    connect(configurationService, &ConfigurationService::configurationCompleted, this, [this, loadLaunchItemsForContainer, normalizeLaunchItem](const Models::DockContainer& container, const QVector<Models::LaunchItem>& pendingLaunchItems)
    {
        if (!containerManagerService)
            return;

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
        canvas->addContainer(draft)->raise();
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
        if (!canvas || !configurationService || configurationService->isConfiguring())
            return;
        if (!containersById.contains(id))
            return;

        configuringId = id;
        const Models::DockContainer container = containersById.value(id);
        if (auto* w = canvas->containerWidget(id))
            w->raise();
        QRect rect(container.positionX, container.positionY, container.width, container.height);
        if (auto* w = canvas->containerWidget(id))
            rect = w->geometry();
        configurationService->beginConfiguration(container, rect, loadLaunchItemsForContainer(id).items);
    });

    connect(canvas, &DesktopCanvasWidget::deleteRequested, this, [this](const QUuid& id)
    {
        if (!containerManagerService || !canvas)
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

    if (canvas && containerManagerService)
    {
        const auto containers = containerManagerService->loadContainers();
        for (const auto& c : containers)
            containersById.insert(c.id, c);
        canvas->setContainers(containers);

        for (const auto& c : containers)
        {
            if (auto* w = canvas->containerWidget(c.id))
            {
                const auto launchView = loadLaunchItemsForContainer(c.id);
                w->setLaunchItems(launchView.items, launchView.containerItemIds);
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
    });
}

DeskDock::~DeskDock()
{
}
