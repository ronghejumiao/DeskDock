#include "Data/AppDatabase.h"
#include <QDir>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

QString AppDatabase::connectionName()
{
    return "DeskDock_AppDatabase";
}

QString AppDatabase::databasePath()
{
    QString appData = qEnvironmentVariable("APPDATA");
    if (appData.isEmpty())
        appData = QDir::homePath();

    QDir base(appData);
    base.mkpath("DeskDock");
    return base.filePath("DeskDock/deskdock.db");
}

QSqlDatabase AppDatabase::database()
{
    const QString name = connectionName();
    if (QSqlDatabase::contains(name))
        return QSqlDatabase::database(name);

    return QSqlDatabase::addDatabase("QSQLITE", name);
}

bool AppDatabase::ensureInitialized()
{
    QSqlDatabase db = database();
    if (!db.isValid())
        return false;

    db.setDatabaseName(databasePath());
    if (!db.isOpen() && !db.open())
        return false;

    QSqlQuery pragma(db);
    pragma.exec("PRAGMA foreign_keys = ON");

    QSqlQuery q(db);
    const QString createDockContainers =
        "CREATE TABLE IF NOT EXISTS DockContainers ("
        "Id TEXT NOT NULL PRIMARY KEY,"
        "Name TEXT NOT NULL,"
        "Description TEXT NULL,"
        "Mode INTEGER NOT NULL,"
        "DockSide INTEGER NULL,"
        "PositionX REAL NOT NULL,"
        "PositionY REAL NOT NULL,"
        "Width REAL NOT NULL,"
        "Height REAL NOT NULL,"
        "ZIndex INTEGER NOT NULL,"
        "BackgroundColor TEXT NULL,"
        "Opacity REAL NOT NULL,"
        "IsVisible INTEGER NOT NULL,"
        "CreatedAt TEXT NOT NULL,"
        "UpdatedAt TEXT NOT NULL"
        ")";

    if (!q.exec(createDockContainers))
        return false;

    const QString createLaunchItems =
        "CREATE TABLE IF NOT EXISTS LaunchItems ("
        "Id TEXT NOT NULL PRIMARY KEY,"
        "Name TEXT NOT NULL,"
        "FilePath TEXT NOT NULL,"
        "Arguments TEXT NULL,"
        "WorkingDirectory TEXT NULL,"
        "IconPath TEXT NULL,"
        "IconData BLOB NULL,"
        "Description TEXT NULL,"
        "Category TEXT NULL,"
        "Tags TEXT NULL,"
        "LaunchCount INTEGER NOT NULL DEFAULT 0,"
        "LastLaunchedAt TEXT NULL,"
        "CreatedAt TEXT NOT NULL,"
        "UpdatedAt TEXT NOT NULL"
        ")";

    if (!q.exec(createLaunchItems))
        return false;

    const QString createContainerItems =
        "CREATE TABLE IF NOT EXISTS ContainerItems ("
        "Id TEXT NOT NULL PRIMARY KEY,"
        "ContainerId TEXT NOT NULL,"
        "LaunchItemId TEXT NOT NULL,"
        "DisplayOrder INTEGER NOT NULL DEFAULT 0,"
        "PositionX REAL NULL,"
        "PositionY REAL NULL,"
        "CustomName TEXT NULL,"
        "CustomIcon TEXT NULL,"
        "IsPinned INTEGER NOT NULL DEFAULT 0,"
        "CreatedAt TEXT NOT NULL,"
        "FOREIGN KEY(ContainerId) REFERENCES DockContainers(Id) ON DELETE CASCADE,"
        "FOREIGN KEY(LaunchItemId) REFERENCES LaunchItems(Id) ON DELETE CASCADE"
        ")";

    if (!q.exec(createContainerItems))
        return false;

    const QString createWidgets =
        "CREATE TABLE IF NOT EXISTS Widgets ("
        "Id TEXT NOT NULL PRIMARY KEY,"
        "WidgetType TEXT NOT NULL,"
        "Name TEXT NOT NULL,"
        "Configuration TEXT NULL,"
        "ContainerId TEXT NOT NULL,"
        "PositionX REAL NULL,"
        "PositionY REAL NULL,"
        "Width REAL NOT NULL,"
        "Height REAL NOT NULL,"
        "IsEnabled INTEGER NOT NULL DEFAULT 1,"
        "CreatedAt TEXT NOT NULL,"
        "UpdatedAt TEXT NOT NULL,"
        "FOREIGN KEY(ContainerId) REFERENCES DockContainers(Id) ON DELETE CASCADE"
        ")";

    if (!q.exec(createWidgets))
        return false;

    const QString createUserSettings =
        "CREATE TABLE IF NOT EXISTS UserSettings ("
        "Id TEXT NOT NULL PRIMARY KEY,"
        "SettingKey TEXT NOT NULL,"
        "SettingValue TEXT NOT NULL,"
        "SettingType TEXT NOT NULL,"
        "Category TEXT NOT NULL,"
        "Description TEXT NULL,"
        "CreatedAt TEXT NOT NULL,"
        "UpdatedAt TEXT NOT NULL"
        ")";

    if (!q.exec(createUserSettings))
        return false;

    const QString createUsageStatistics =
        "CREATE TABLE IF NOT EXISTS UsageStatistics ("
        "Id TEXT NOT NULL PRIMARY KEY,"
        "LaunchItemId TEXT NOT NULL,"
        "LaunchDate TEXT NOT NULL,"
        "LaunchCount INTEGER NOT NULL DEFAULT 0,"
        "TotalUsageTime INTEGER NOT NULL DEFAULT 0,"
        "LastLaunchedAt TEXT NULL,"
        "FOREIGN KEY(LaunchItemId) REFERENCES LaunchItems(Id) ON DELETE CASCADE"
        ")";

    if (!q.exec(createUsageStatistics))
        return false;

    QSqlQuery idx(db);
    idx.exec("CREATE INDEX IF NOT EXISTS IX_DockContainers_ZIndex ON DockContainers (ZIndex)");
    idx.exec("CREATE INDEX IF NOT EXISTS IX_LaunchItems_Category ON LaunchItems (Category)");
    idx.exec("CREATE INDEX IF NOT EXISTS IX_ContainerItems_ContainerId_DisplayOrder ON ContainerItems (ContainerId, DisplayOrder)");
    idx.exec("CREATE UNIQUE INDEX IF NOT EXISTS UX_UserSettings_SettingKey ON UserSettings (SettingKey)");
    idx.exec("CREATE INDEX IF NOT EXISTS IX_UsageStatistics_LaunchDate ON UsageStatistics (LaunchDate)");

    return true;
}
