#include "DeskDock.h"
#include "Data/AppDatabase.h"
#include "Services/DesktopService.h"
#include "Services/ContainerManagerService.h"
#include <QtWidgets/QApplication>
#include <QDebug>
#include <QMetaType>
#include <QSqlDatabase>
#include <QTimer>

namespace
{
    QtMessageHandler gPreviousMessageHandler = nullptr;

    void filteredQtMessageHandler(QtMsgType type, const QMessageLogContext& context, const QString& message)
    {
        if (message.startsWith(QStringLiteral("QWindowsWindow::setGeometry: Unable to set geometry")))
            return;

        if (gPreviousMessageHandler)
        {
            gPreviousMessageHandler(type, context, message);
            return;
        }

        qt_message_output(type, context, message);
    }
}

int main(int argc, char* argv[])
{
    gPreviousMessageHandler = qInstallMessageHandler(filteredQtMessageHandler);
    QApplication app(argc, argv);

    qRegisterMetaType<Models::DockContainer>("Models::DockContainer");

    qDebug().noquote() << "[Debug][Main] Application starting";

    static const bool kDebugDelayHideIcons = false;

    DesktopService desktopService;
    if (!kDebugDelayHideIcons)
    {
        desktopService.hideDesktopIcons();
        qDebug().noquote() << "[Debug][Main] Desktop icons hidden=" << desktopService.isHidden();
    }

    QObject::connect(&app, &QApplication::aboutToQuit, [&desktopService]()
    {
        desktopService.showDesktopIcons();
    });

    bool dbOk = AppDatabase::ensureInitialized();
    qDebug().noquote() << "[Debug][Main] Database initialized=" << dbOk << " path=" << AppDatabase::databasePath();
    if (dbOk)
    {
        DockContainerRepository repo(AppDatabase::database());
        DockContainerService dockContainerService(std::move(repo));
        ContainerManagerService containerManager(std::move(dockContainerService));
        QVector<Models::DockContainer> containers = containerManager.loadContainers();
        qDebug().noquote() << "[Debug][Main] Loaded DockContainers=" << containers.size();
    }

    DeskDock window;
    qDebug().noquote() << "[Debug][Main] DeskDock controller created";

    if (kDebugDelayHideIcons)
    {
        QTimer::singleShot(500, &app, [&desktopService]()
        {
            desktopService.hideDesktopIcons();
            qDebug().noquote() << "[Debug][Main] Desktop icons hidden (delayed)=" << desktopService.isHidden();
        });
    }

    return app.exec();
}
