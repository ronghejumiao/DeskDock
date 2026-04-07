#pragma once

#include <QSqlDatabase>
#include <QString>

class AppDatabase
{
public:
    static QString databasePath();
    static bool ensureInitialized();
    static QSqlDatabase database();

private:
    static QString connectionName();
};
