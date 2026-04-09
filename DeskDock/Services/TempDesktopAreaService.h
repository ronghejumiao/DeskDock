#pragma once

#include "Models/LaunchItem.h"

#include <QObject>
#include <QHash>
#include <QSet>
#include <QVector>

class QFileSystemWatcher;
class QTimer;

// Watches Windows desktop folders and exposes items that were newly created while running.
// This is intentionally "temporary": it does not persist to the app database.
class TempDesktopAreaService : public QObject
{
    Q_OBJECT

public:
    explicit TempDesktopAreaService(QObject* parent = nullptr);

    bool isRunning() const;
    QVector<Models::LaunchItem> items() const;

public slots:
    void start();
    void stop();
    void dismissItem(const QString& filePath);

signals:
    void itemsChanged(const QVector<Models::LaunchItem>& items);

private:
    void rebuildWatchList();
    void scheduleScan();
    void scanNow();

    QStringList desktopFolders() const;
    QHash<QString, QString> scanCurrentPathMap() const;
    static QString normalizePathKey(const QString& path);
    static Models::LaunchItem makeLaunchItemFromFile(const QString& absoluteFilePath);

    QFileSystemWatcher* watcher = nullptr;
    QTimer* scanDebounceTimer = nullptr;

    bool running = false;
    QSet<QString> baselinePaths; // snapshot at start()
    QSet<QString> dismissedPaths; // paths user removed from temp area during this run
    QVector<Models::LaunchItem> currentItems; // derived from "new since baseline" + still exists
};
