#include "Services/TempDesktopAreaService.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QHash>
#include <QStandardPaths>
#include <QTimer>
#include <algorithm>

namespace
{
    constexpr int kScanDebounceMs = 220;
    constexpr int kMaxTempItems = 120;
}

TempDesktopAreaService::TempDesktopAreaService(QObject* parent)
    : QObject(parent)
    , watcher(new QFileSystemWatcher(this))
    , scanDebounceTimer(new QTimer(this))
{
    scanDebounceTimer->setSingleShot(true);
    scanDebounceTimer->setInterval(kScanDebounceMs);

    connect(scanDebounceTimer, &QTimer::timeout, this, [this]()
    {
        scanNow();
    });

    connect(watcher, &QFileSystemWatcher::directoryChanged, this, [this](const QString&)
    {
        scheduleScan();
    });

    connect(watcher, &QFileSystemWatcher::fileChanged, this, [this](const QString&)
    {
        scheduleScan();
    });
}

bool TempDesktopAreaService::isRunning() const
{
    return running;
}

QVector<Models::LaunchItem> TempDesktopAreaService::items() const
{
    return currentItems;
}

void TempDesktopAreaService::start()
{
    if (running)
        return;

    running = true;
    baselinePaths.clear();
    dismissedPaths.clear();
    currentItems.clear();

    rebuildWatchList();

    // Snapshot current desktop content as baseline: only new files after this point should appear.
    const auto currentMap = scanCurrentPathMap();
    for (auto it = currentMap.constBegin(); it != currentMap.constEnd(); ++it)
        baselinePaths.insert(it.key());

    emit itemsChanged(currentItems);
}

void TempDesktopAreaService::stop()
{
    if (!running)
        return;

    running = false;

    if (watcher)
    {
        watcher->removePaths(watcher->directories());
        watcher->removePaths(watcher->files());
    }

    baselinePaths.clear();
    dismissedPaths.clear();
    currentItems.clear();
    emit itemsChanged(currentItems);
}

void TempDesktopAreaService::dismissItem(const QString& filePath)
{
    if (!running)
        return;

    const QString key = normalizePathKey(filePath);
    if (key.isEmpty())
        return;

    dismissedPaths.insert(key);

    bool changed = false;
    for (int i = currentItems.size() - 1; i >= 0; --i)
    {
        if (normalizePathKey(currentItems[i].filePath) == key)
        {
            currentItems.removeAt(i);
            changed = true;
        }
    }

    if (changed)
        emit itemsChanged(currentItems);
}

void TempDesktopAreaService::rebuildWatchList()
{
    if (!watcher)
        return;

    watcher->removePaths(watcher->directories());
    watcher->removePaths(watcher->files());

    const QStringList folders = desktopFolders();
    QStringList existing;
    for (const auto& f : folders)
    {
        if (QDir(f).exists())
            existing.push_back(f);
    }
    if (!existing.isEmpty())
        watcher->addPaths(existing);
}

void TempDesktopAreaService::scheduleScan()
{
    if (!running || !scanDebounceTimer)
        return;
    scanDebounceTimer->start();
}

QStringList TempDesktopAreaService::desktopFolders() const
{
    QStringList out;

    const QString userDesktop = QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
    if (!userDesktop.trimmed().isEmpty())
        out.push_back(QDir::toNativeSeparators(userDesktop.trimmed()));

    const QString publicProfile = qEnvironmentVariable("PUBLIC");
    if (!publicProfile.trimmed().isEmpty())
    {
        const QString publicDesktop = QDir::toNativeSeparators(publicProfile.trimmed() + QStringLiteral("\\Desktop"));
        out.push_back(publicDesktop);
    }

    out.removeDuplicates();
    return out;
}

QString TempDesktopAreaService::normalizePathKey(const QString& path)
{
    return QDir::fromNativeSeparators(path.trimmed()).toLower();
}

Models::LaunchItem TempDesktopAreaService::makeLaunchItemFromFile(const QString& absoluteFilePath)
{
    QFileInfo fi(absoluteFilePath);

    Models::LaunchItem li;
    li.id = QUuid::createUuid();
    li.filePath = fi.absoluteFilePath();
    li.arguments.clear();
    li.workingDirectory = fi.absolutePath();
    li.iconPath.clear();
    li.iconData.clear();
    li.description.clear();
    li.category.clear();
    li.tags.clear();
    li.launchCount = 0;
    li.lastLaunchedAt = QDateTime();
    li.createdAt = QDateTime::currentDateTimeUtc();
    li.updatedAt = li.createdAt;

    // Prefer a clean display name without ".lnk" suffix.
    QString name = fi.completeBaseName();
    if (name.trimmed().isEmpty())
        name = fi.fileName();
    li.name = name.trimmed();

    return li;
}

QHash<QString, QString> TempDesktopAreaService::scanCurrentPathMap() const
{
    QHash<QString, QString> out;

    const QStringList folders = desktopFolders();
    for (const QString& folder : folders)
    {
        QDir dir(folder);
        if (!dir.exists())
            continue;

        const QFileInfoList infos = dir.entryInfoList(
            QDir::Files | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System,
            QDir::Time);

        for (const auto& fi : infos)
        {
            const QString abs = fi.absoluteFilePath();
            const QString key = normalizePathKey(abs);
            if (key.isEmpty())
                continue;

            // Prefer the first-seen original path; casing is not important, but nicer for display.
            if (!out.contains(key))
                out.insert(key, abs);
        }
    }

    return out;
}

void TempDesktopAreaService::scanNow()
{
    if (!running)
        return;

    const auto currentMap = scanCurrentPathMap();
    QSet<QString> currentKeys;
    currentKeys.reserve(currentMap.size());
    for (auto it = currentMap.constBegin(); it != currentMap.constEnd(); ++it)
        currentKeys.insert(it.key());

    QVector<Models::LaunchItem> nextItems;

    // Keep only items still present.
    nextItems.reserve(currentItems.size());
    for (const auto& li : currentItems)
    {
        const QString key = normalizePathKey(li.filePath);
        if (key.isEmpty())
            continue;
        if (!currentKeys.contains(key))
            continue;
        Models::LaunchItem kept = li;
        // If the file still exists, keep the original-cased path from current scan for display.
        if (currentMap.contains(key))
            kept.filePath = currentMap.value(key);
        nextItems.push_back(std::move(kept));
    }

    // Add newly created files (not in baseline, not already tracked).
    QSet<QString> alreadyTracked;
    alreadyTracked.reserve(nextItems.size());
    for (const auto& li : nextItems)
        alreadyTracked.insert(normalizePathKey(li.filePath));

    for (auto it = currentMap.constBegin(); it != currentMap.constEnd(); ++it)
    {
        const QString& key = it.key();
        const QString& abs = it.value();
        if (baselinePaths.contains(key) || dismissedPaths.contains(key))
            continue;
        if (alreadyTracked.contains(key))
            continue;

        Models::LaunchItem li = makeLaunchItemFromFile(abs);
        nextItems.push_back(std::move(li));

        if (nextItems.size() >= kMaxTempItems)
            break;
    }

    // Stable ordering: newest first by file mtime where possible.
    std::sort(nextItems.begin(), nextItems.end(), [](const Models::LaunchItem& a, const Models::LaunchItem& b)
    {
        const QFileInfo fa(a.filePath);
        const QFileInfo fb(b.filePath);
        const QDateTime ta = fa.exists() ? fa.lastModified() : QDateTime();
        const QDateTime tb = fb.exists() ? fb.lastModified() : QDateTime();
        return ta > tb;
    });

    // Emit only on changes.
    auto same = [](const QVector<Models::LaunchItem>& x, const QVector<Models::LaunchItem>& y) -> bool
    {
        if (x.size() != y.size())
            return false;
        for (int i = 0; i < x.size(); ++i)
        {
            if (normalizePathKey(x[i].filePath) != normalizePathKey(y[i].filePath))
                return false;
        }
        return true;
    };

    if (same(currentItems, nextItems))
        return;

    currentItems = std::move(nextItems);
    emit itemsChanged(currentItems);
}
