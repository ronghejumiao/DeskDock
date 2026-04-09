#include "Services/AppDiscoveryService.h"
#include "Utils/ShellLinkResolver.h"
#include "Utils/UwpAppsEnumerator.h"
#include "Utils/RegistryAppsEnumerator.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QSettings>
#include <QSet>
#include <QUrl>

namespace
{
    bool looksLikeUrlScheme(const QString& s)
    {
        const QString trimmed = s.trimmed();
        if (trimmed.isEmpty())
            return false;
        const QUrl url(trimmed);
        return url.isValid() && !url.isLocalFile() && !url.scheme().isEmpty();
    }

    QString normalizeNameKey(QString s)
    {
        // Keep ASCII-only normalization to avoid locale-dependent behavior.
        // This is used as a heuristic key for matching executable names.
        s = s.trimmed().toLower();
        QString out;
        out.reserve(s.size());
        for (QChar ch : s)
        {
            if (ch.isLetterOrNumber())
                out.push_back(ch);
        }
        return out;
    }

    bool isSuspiciousLoaderExe(const QString& absolutePath)
    {
        const QString base = QFileInfo(absolutePath).fileName().trimmed().toLower();
        // Keep this list conservative; we only want to rewrite targets when we're confident.
        static const QSet<QString> blocked = {
            QStringLiteral("neacloader.exe"),
            QStringLiteral("eaclauncher.exe"),
            QStringLiteral("easyanticheat_launcher.exe"),
            QStringLiteral("easyanticheat.exe"),
            QStringLiteral("ealauncher.exe"),
            QStringLiteral("anticheatlauncher.exe"),
        };
        if (blocked.contains(base))
            return true;

        // Generic pattern fallback.
        return base.contains(QStringLiteral("anticheat")) || base.endsWith(QStringLiteral("loader.exe"));
    }

    int scoreMainExeCandidate(const QFileInfo& fi, const QStringList& nameKeys)
    {
        if (!fi.exists() || !fi.isFile())
            return -1;
        if (fi.suffix().compare(QStringLiteral("exe"), Qt::CaseInsensitive) != 0)
            return -1;

        const QString baseLower = fi.completeBaseName().toLower();
        const QString fileLower = fi.fileName().toLower();
        if (fileLower.isEmpty())
            return -1;

        // Filter obvious non-main executables.
        static const QStringList badTokens = {
            QStringLiteral("unins"),
            QStringLiteral("uninstall"),
            QStringLiteral("setup"),
            QStringLiteral("installer"),
            QStringLiteral("install"),
            QStringLiteral("vcredist"),
            QStringLiteral("dxsetup"),
            QStringLiteral("directx"),
            QStringLiteral("redist"),
            QStringLiteral("crash"),
            QStringLiteral("reporter"),
            QStringLiteral("helper"),
            QStringLiteral("service"),
            QStringLiteral("updater"),
        };
        for (const auto& t : badTokens)
        {
            if (baseLower.contains(t))
                return -1;
        }

        // Avoid selecting the same kind of loader again.
        if (isSuspiciousLoaderExe(fi.absoluteFilePath()))
            return -1;

        int score = 0;
        const QString baseKey = normalizeNameKey(fi.completeBaseName());
        for (const auto& k : nameKeys)
        {
            if (k.isEmpty())
                continue;
            if (baseKey == k)
                score += 900;
            else if (baseKey.contains(k) || k.contains(baseKey))
                score += 450;
        }

        if (baseLower.contains(QStringLiteral("launcher")))
            score += 220;

        // Prefer larger binaries (often the main game exe).
        const qint64 size = fi.size();
        if (size > 0)
            score += int(qMin<qint64>(500, size / (1024 * 1024)));

        return score;
    }

    QString tryUpgradeLoaderExeTarget(
        const QString& displayName,
        const QString& targetPath,
        const QString& workingDirectory,
        const QString& iconPathHint)
    {
        QFileInfo targetFi(targetPath.trimmed());
        if (!targetFi.exists() || !targetFi.isFile())
            return QString();

        if (!isSuspiciousLoaderExe(targetFi.absoluteFilePath()))
            return QString();

        QStringList dirs;
        const QString targetDir = QDir::toNativeSeparators(targetFi.absolutePath());
        if (!targetDir.isEmpty() && QDir(targetDir).exists())
            dirs.push_back(targetDir);

        // Many games put a loader under a subfolder like "_retail_" and the launcher/main exe one level up.
        const QString parentDir = QDir::toNativeSeparators(QFileInfo(targetDir).absolutePath());
        if (!parentDir.isEmpty() && parentDir != targetDir && QDir(parentDir).exists())
            dirs.push_back(parentDir);

        const QString wd = QDir::toNativeSeparators(workingDirectory.trimmed());
        if (!wd.isEmpty() && QDir(wd).exists())
            dirs.push_back(wd);

        QString iconHint = iconPathHint.trimmed();
        // iconPath may be "path,index".
        const int comma = iconHint.lastIndexOf(',');
        if (comma > 0)
        {
            bool ok = false;
            iconHint.mid(comma + 1).trimmed().toInt(&ok);
            if (ok)
                iconHint = iconHint.left(comma).trimmed();
        }
        QFileInfo iconFi(iconHint);
        if (iconFi.exists())
        {
            const QString iconDir = QDir::toNativeSeparators(iconFi.isDir() ? iconFi.absoluteFilePath() : iconFi.absolutePath());
            if (!iconDir.isEmpty() && QDir(iconDir).exists())
                dirs.push_back(iconDir);
        }

        dirs.removeDuplicates();
        if (dirs.isEmpty())
            return QString();

        // Build heuristic name keys from displayName and folder names.
        QStringList keys;
        keys.push_back(normalizeNameKey(displayName));
        keys.push_back(normalizeNameKey(QFileInfo(parentDir).fileName()));
        keys.push_back(normalizeNameKey(QFileInfo(targetDir).fileName()));
        keys.removeDuplicates();

        QFileInfo best;
        int bestScore = -1;
        for (const auto& d : dirs)
        {
            QDir dir(d);
            const QFileInfoList exes = dir.entryInfoList(QStringList() << QStringLiteral("*.exe"), QDir::Files | QDir::NoDotAndDotDot);
            for (const auto& fi : exes)
            {
                const int s = scoreMainExeCandidate(fi, keys);
                if (s > bestScore)
                {
                    bestScore = s;
                    best = fi;
                }
            }
        }

        // Only rewrite if we're reasonably confident.
        if (bestScore >= 700 && best.exists())
            return QDir::toNativeSeparators(best.absoluteFilePath());

        return QString();
    }

    std::optional<int> tryExtractSteamAppId(const QString& filePath, const QString& arguments)
    {
        const QString fp = filePath.trimmed();
        const QString args = arguments.trimmed();

        static const QRegularExpression steamUrlRe(
            // Match anywhere: covers "steam://..." and also "shell:AppsFolder\\steam://...".
            QStringLiteral("steam://(rungameid|run|launch)/([0-9]+)"),
            QRegularExpression::CaseInsensitiveOption);
        auto m = steamUrlRe.match(fp);
        if (m.hasMatch())
            return m.captured(2).toInt();

        m = steamUrlRe.match(args);
        if (m.hasMatch())
            return m.captured(2).toInt();

        static const QRegularExpression appLaunchRe(
            QStringLiteral("(^|\\s)-applaunch\\s+([0-9]+)(\\s|$)"),
            QRegularExpression::CaseInsensitiveOption);
        m = appLaunchRe.match(args);
        if (m.hasMatch())
            return m.captured(2).toInt();

        return std::nullopt;
    }

    struct SteamLibraryHint
    {
        QString libraryRoot;  // e.g. E:\SteamLibrary
        QString installDir;   // e.g. Stardew Valley
    };

    std::optional<SteamLibraryHint> tryParseSteamLibraryHintFromPath(const QString& absoluteFilePath)
    {
        const QString p = QDir::fromNativeSeparators(absoluteFilePath.trimmed());
        const QString lower = p.toLower();
        const QString marker = QStringLiteral("/steamapps/common/");
        const int idx = lower.indexOf(marker);
        if (idx < 0)
            return std::nullopt;

        const int start = idx + marker.size();
        if (start >= p.size())
            return std::nullopt;

        const int slash = p.indexOf(QLatin1Char('/'), start);
        const QString installDir = (slash >= 0) ? p.mid(start, slash - start) : p.mid(start);
        if (installDir.trimmed().isEmpty())
            return std::nullopt;

        SteamLibraryHint out;
        out.libraryRoot = QDir::toNativeSeparators(p.left(idx));
        out.installDir = installDir.trimmed();
        return out;
    }

    std::optional<int> tryExtractSteamAppIdFromFilePath(const QString& filePath)
    {
        auto hint = tryParseSteamLibraryHintFromPath(filePath);
        if (!hint.has_value())
            return std::nullopt;

        const QString libRootKey = QDir::fromNativeSeparators(hint->libraryRoot).toLower();
        const QString installDirKey = hint->installDir.toLower();

        static QHash<QString, QHash<QString, int>> cacheByLibraryRoot;
        if (!cacheByLibraryRoot.contains(libRootKey))
        {
            QHash<QString, int> map;
            const QString steamapps = QDir::toNativeSeparators(hint->libraryRoot + QStringLiteral("\\steamapps"));
            QDir d(steamapps);
            if (d.exists())
            {
                const QFileInfoList manifests = d.entryInfoList(
                    QStringList() << QStringLiteral("appmanifest_*.acf"),
                    QDir::Files | QDir::NoDotAndDotDot);

                static const QRegularExpression installdirRe(
                    QStringLiteral("\"installdir\"\\s*\"([^\"]+)\""),
                    QRegularExpression::CaseInsensitiveOption);

                static const QRegularExpression appIdRe(
                    QStringLiteral("^appmanifest_([0-9]+)\\.acf$"),
                    QRegularExpression::CaseInsensitiveOption);

                for (const auto& fi : manifests)
                {
                    const auto m = appIdRe.match(fi.fileName());
                    if (!m.hasMatch())
                        continue;

                    bool ok = false;
                    const int appId = m.captured(1).toInt(&ok);
                    if (!ok || appId <= 0)
                        continue;

                    QFile f(fi.absoluteFilePath());
                    if (!f.open(QIODevice::ReadOnly))
                        continue;

                    const QByteArray bytes = f.readAll();
                    const QString text = QString::fromUtf8(bytes);
                    const auto mm = installdirRe.match(text);
                    if (!mm.hasMatch())
                        continue;

                    const QString installDir = mm.captured(1).trimmed();
                    if (installDir.isEmpty())
                        continue;

                    const QString key = installDir.toLower();
                    if (!map.contains(key))
                        map.insert(key, appId);
                }
            }

            cacheByLibraryRoot.insert(libRootKey, map);
        }

        const auto& map = cacheByLibraryRoot.value(libRootKey);
        if (map.contains(installDirKey))
            return map.value(installDirKey);

        return std::nullopt;
    }

    QString steamInstallPath()
    {
        QSettings s(QStringLiteral("HKEY_CURRENT_USER\\Software\\Valve\\Steam"), QSettings::NativeFormat);
        QString p = s.value(QStringLiteral("SteamPath")).toString().trimmed();
        if (p.isEmpty())
            p = s.value(QStringLiteral("InstallPath")).toString().trimmed();

        if (p.isEmpty())
        {
            const QString pf86 = qEnvironmentVariable("ProgramFiles(x86)");
            if (!pf86.isEmpty())
                p = QDir::toNativeSeparators(pf86 + QStringLiteral("\\Steam"));
        }

        if (p.isEmpty())
            return QString();

        QFileInfo fi(p);
        if (!fi.exists())
            return QString();

        return QDir::toNativeSeparators(fi.absoluteFilePath());
    }

    QString unescapeSteamVdfPath(QString p)
    {
        // Steam VDF often stores paths like D:\\SteamLibrary
        p = p.trimmed();
        p.replace(QStringLiteral("\\\\"), QStringLiteral("\\"));
        return QDir::toNativeSeparators(p);
    }

    QStringList steamLibraryRootsFromLibraryFoldersVdf(const QString& steamRoot)
    {
        QStringList out;
        const QString root = QDir::toNativeSeparators(steamRoot.trimmed());
        if (root.isEmpty())
            return out;

        // Steam root itself is also a library.
        if (QDir(root).exists())
            out.push_back(root);

        const QString vdfPath = QDir::toNativeSeparators(root + QStringLiteral("\\steamapps\\libraryfolders.vdf"));
        QFile f(vdfPath);
        if (!f.exists() || !f.open(QIODevice::ReadOnly))
        {
            out.removeDuplicates();
            return out;
        }

        const QString text = QString::fromUtf8(f.readAll());

        // New format: "path" "D:\\SteamLibrary"
        static const QRegularExpression pathRe(
            QStringLiteral("\"path\"\\s*\"([^\"]+)\""),
            QRegularExpression::CaseInsensitiveOption);
        auto it = pathRe.globalMatch(text);
        while (it.hasNext())
        {
            const auto m = it.next();
            const QString p = unescapeSteamVdfPath(m.captured(1));
            if (!p.isEmpty() && QDir(p).exists())
                out.push_back(p);
        }

        // Legacy format: "1" "E:\\SteamLibrary"
        static const QRegularExpression legacyRe(
            QStringLiteral("\"[0-9]+\"\\s*\"([A-Za-z]:\\\\[^\"]+)\""),
            QRegularExpression::CaseInsensitiveOption);
        it = legacyRe.globalMatch(text);
        while (it.hasNext())
        {
            const auto m = it.next();
            const QString p = unescapeSteamVdfPath(m.captured(1));
            if (!p.isEmpty() && QDir(p).exists())
                out.push_back(p);
        }

        out.removeDuplicates();
        return out;
    }

    QString tryResolveSteamIconFromDesktopUrlShortcuts(int appId)
    {
        if (appId <= 0)
            return QString();

        static bool built = false;
        static QHash<int, QString> iconByAppId;
        if (!built)
        {
            built = true;

            QStringList roots;
            const QString userDesktop = QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
            if (!userDesktop.isEmpty() && QDir(userDesktop).exists())
                roots.push_back(QDir::toNativeSeparators(userDesktop));

            const QString pub = qEnvironmentVariable("PUBLIC");
            if (!pub.isEmpty())
            {
                const QString publicDesktop = QDir::toNativeSeparators(pub + QStringLiteral("\\Desktop"));
                if (QDir(publicDesktop).exists())
                    roots.push_back(publicDesktop);
            }

            static const QRegularExpression urlRe(
                QStringLiteral("(?im)^\\s*URL\\s*=\\s*steam://rungameid/([0-9]+)\\s*$"));
            static const QRegularExpression iconRe(
                QStringLiteral("(?im)^\\s*IconFile\\s*=\\s*(.+\\.ico)\\s*$"));

            for (const auto& root : roots)
            {
                QDirIterator it(root, QStringList() << QStringLiteral("*.url"), QDir::Files, QDirIterator::NoIteratorFlags);
                while (it.hasNext())
                {
                    const QString file = it.next();
                    QFile f(file);
                    if (!f.open(QIODevice::ReadOnly))
                        continue;
                    const QString t = QString::fromUtf8(f.readAll());
                    const auto mu = urlRe.match(t);
                    const auto mi = iconRe.match(t);
                    if (!mu.hasMatch() || !mi.hasMatch())
                        continue;

                    bool ok = false;
                    const int id = mu.captured(1).toInt(&ok);
                    if (!ok || id <= 0)
                        continue;

                    QString iconPath = mi.captured(1).trimmed();
                    if (iconPath.size() >= 2 && iconPath.startsWith('"') && iconPath.endsWith('"'))
                        iconPath = iconPath.mid(1, iconPath.size() - 2);
                    iconPath = QDir::toNativeSeparators(iconPath);
                    if (iconPath.isEmpty() || !QFileInfo(iconPath).exists())
                        continue;

                    if (!iconByAppId.contains(id))
                        iconByAppId.insert(id, iconPath);
                }
            }
        }

        const QString iconPath = iconByAppId.value(appId).trimmed();
        if (!iconPath.isEmpty() && QFileInfo(iconPath).exists())
            return QDir::toNativeSeparators(QFileInfo(iconPath).absoluteFilePath());
        return QString();
    }

    QString tryFindSteamInstallDirNameFromManifest(const QString& steamappsDir, int appId)
    {
        if (steamappsDir.trimmed().isEmpty() || appId <= 0)
            return QString();

        const QString manifestPath = QDir::toNativeSeparators(steamappsDir + QStringLiteral("\\appmanifest_") + QString::number(appId) + QStringLiteral(".acf"));
        QFile f(manifestPath);
        if (!f.exists() || !f.open(QIODevice::ReadOnly))
            return QString();

        const QString text = QString::fromUtf8(f.readAll());
        static const QRegularExpression installdirRe(
            QStringLiteral("\"installdir\"\\s*\"([^\"]+)\""),
            QRegularExpression::CaseInsensitiveOption);
        const auto m = installdirRe.match(text);
        if (!m.hasMatch())
            return QString();
        return m.captured(1).trimmed();
    }

    int scoreSteamExeCandidate(const QFileInfo& fi, const QString& installDirName, const QString& displayName)
    {
        if (!fi.exists() || !fi.isFile())
            return -1;
        const QString suffix = fi.suffix().toLower();
        if (suffix != QStringLiteral("exe"))
            return -1;

        const QString pathLower = QDir::fromNativeSeparators(fi.absoluteFilePath()).toLower();
        const QString baseLower = fi.completeBaseName().toLower();

        auto norm = [](QString s) -> QString
        {
            s = s.toLower();
            s.remove(QRegularExpression(QStringLiteral("[^a-z0-9]+")));
            return s;
        };

        // Filter obvious installers/launchers/redistributables.
        static const QStringList badTokens = {
            QStringLiteral("unins"),
            QStringLiteral("uninstall"),
            QStringLiteral("setup"),
            QStringLiteral("installer"),
            QStringLiteral("install"),
            QStringLiteral("vcredist"),
            QStringLiteral("dxsetup"),
            QStringLiteral("directx"),
            QStringLiteral("redist"),
            QStringLiteral("crash"),
            QStringLiteral("reporter"),
            QStringLiteral("unitycrashhandler"),
        };
        for (const auto& t : badTokens)
        {
            if (baseLower.contains(t) || pathLower.contains(QStringLiteral("\\") + t) || pathLower.contains(QStringLiteral("/") + t))
                return -1;
        }

        const qint64 size = fi.size();
        if (size > 0 && size < 200 * 1024) // too small to be the main game exe
            return -1;

        int score = 0;

        const QString installNorm = norm(installDirName);
        const QString displayNorm = norm(displayName);
        const QString baseNorm = norm(fi.completeBaseName());

        if (!installNorm.isEmpty() && (baseNorm == installNorm || baseNorm.contains(installNorm) || installNorm.contains(baseNorm)))
            score += 600;
        if (!displayNorm.isEmpty() && (baseNorm == displayNorm || baseNorm.contains(displayNorm) || displayNorm.contains(baseNorm)))
            score += 300;

        // Prefer shallower paths.
        const int depth = QDir::fromNativeSeparators(fi.absoluteFilePath()).count(QLatin1Char('/'));
        score += qMax(0, 120 - depth);

        // Prefer larger binaries.
        score += int(qMin<qint64>(500, size / (1024 * 1024)));
        return score;
    }

    QString tryResolveSteamGameExeForIcon(int appId, const QStringList& steamRoots, const QString& displayName)
    {
        if (appId <= 0)
            return QString();

        for (const auto& root : steamRoots)
        {
            const QStringList libraries = steamLibraryRootsFromLibraryFoldersVdf(root);
            for (const auto& lib : libraries)
            {
                const QString steamappsDir = QDir::toNativeSeparators(lib + QStringLiteral("\\steamapps"));
                if (!QDir(steamappsDir).exists())
                    continue;

                const QString installDirName = tryFindSteamInstallDirNameFromManifest(steamappsDir, appId);
                if (installDirName.isEmpty())
                    continue;

                const QString commonDir = QDir::toNativeSeparators(steamappsDir + QStringLiteral("\\common\\") + installDirName);
                if (!QDir(commonDir).exists())
                    continue;

                // Scan a bounded number of exes to find a good "main" exe.
                QFileInfo best;
                int bestScore = -1;
                int seen = 0;
                QDirIterator it(commonDir, QStringList() << QStringLiteral("*.exe"), QDir::Files, QDirIterator::Subdirectories);
                while (it.hasNext())
                {
                    const QString p = it.next();
                    const QFileInfo fi(p);
                    const int s = scoreSteamExeCandidate(fi, installDirName, displayName);
                    if (s > bestScore)
                    {
                        bestScore = s;
                        best = fi;
                    }
                    if (++seen >= 200)
                        break;
                }

                if (bestScore > 0 && best.exists())
                    return QDir::toNativeSeparators(best.absoluteFilePath());
            }
        }

        return QString();
    }

    QByteArray tryLoadSteamIconDataFromRoot(const QString& steamRoot, int appId)
    {
        const QString root = QDir::toNativeSeparators(steamRoot.trimmed());
        if (root.isEmpty())
            return {};

        const QString libCache = QDir::toNativeSeparators(root + QStringLiteral("\\appcache\\librarycache"));
        QDir d(libCache);
        if (!d.exists())
            return {};

        const QString id = QString::number(appId);
        const QStringList legacy = {
            id + QStringLiteral("_icon.jpg"),
            id + QStringLiteral("_icon.png"),
            id + QStringLiteral("_logo.png"),
            id + QStringLiteral("_logo.jpg"),
        };

        for (const auto& name : legacy)
        {
            QFile f(d.filePath(name));
            if (!f.exists())
                continue;
            if (!f.open(QIODevice::ReadOnly))
                continue;
            const QByteArray bytes = f.readAll();
            if (!bytes.isEmpty())
                return bytes;
        }

        QDir idDir(d.filePath(id));
        if (!idDir.exists())
            return {};

        const QFileInfoList hashed = idDir.entryInfoList(
            QStringList() << QStringLiteral("[0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F]*.png")
                          << QStringLiteral("[0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F]*.jpg")
                          << QStringLiteral("[0-9a-fA-F][0-9a-fA-F][0-9a-fA-F][0-9a-fA-F]*.jpeg"),
            QDir::Files | QDir::NoDotAndDotDot,
            QDir::Time);
        for (const auto& fi : hashed)
        {
            const QString baseName = fi.completeBaseName();
            if (baseName.size() != 40)
                continue;
            QFile f(fi.absoluteFilePath());
            if (!f.open(QIODevice::ReadOnly))
                continue;
            const QByteArray bytes = f.readAll();
            if (!bytes.isEmpty())
                return bytes;
        }

        const QStringList preferred = {
            QStringLiteral("logo.png"),
            QStringLiteral("header.jpg"),
            QStringLiteral("library_600x900.jpg"),
            QStringLiteral("library_hero.jpg"),
        };
        for (const auto& name : preferred)
        {
            QFile f(idDir.filePath(name));
            if (!f.exists())
                continue;
            if (!f.open(QIODevice::ReadOnly))
                continue;
            const QByteArray bytes = f.readAll();
            if (!bytes.isEmpty())
                return bytes;
        }

        const QFileInfoList files = idDir.entryInfoList(
            QStringList() << QStringLiteral("*.png") << QStringLiteral("*.jpg") << QStringLiteral("*.jpeg"),
            QDir::Files | QDir::NoDotAndDotDot,
            QDir::Time);
        for (const auto& fi : files)
        {
            QFile f(fi.absoluteFilePath());
            if (!f.open(QIODevice::ReadOnly))
                continue;
            const QByteArray bytes = f.readAll();
            if (!bytes.isEmpty())
                return bytes;
        }

        return {};
    }

    QByteArray tryLoadSteamGameIconData(int appId, const QStringList& steamRoots)
    {
        for (const auto& root : steamRoots)
        {
            const QByteArray bytes = tryLoadSteamIconDataFromRoot(root, appId);
            if (!bytes.isEmpty())
                return bytes;
        }
        return {};
    }

    QStringList steamRootsForCandidate(const Models::LaunchCandidate& c)
    {
        QStringList roots;

        // 1) Registry / default install heuristics.
        const QString reg = steamInstallPath();
        if (!reg.isEmpty())
            roots.push_back(reg);

        // 2) If candidate is launching steam.exe directly, use its directory as root.
        auto maybeAddFromPath = [&roots](const QString& p)
        {
            QFileInfo fi(p.trimmed());
            if (!fi.exists())
                return;
            const QString base = fi.fileName().toLower();
            if (base != QStringLiteral("steam.exe"))
                return;
            const QString dir = QDir::toNativeSeparators(fi.absolutePath());
            if (!dir.isEmpty())
                roots.push_back(dir);
        };

        maybeAddFromPath(c.filePath);

        // iconPath may be "path,index".
        QString iconPath = c.iconPath.trimmed();
        const int comma = iconPath.lastIndexOf(',');
        if (comma > 0)
        {
            bool ok = false;
            iconPath.mid(comma + 1).trimmed().toInt(&ok);
            if (ok)
                iconPath = iconPath.left(comma).trimmed();
        }
        maybeAddFromPath(iconPath);

        roots.removeDuplicates();
        return roots;
    }

    void tryFillSteamIcon(Models::LaunchCandidate& c)
    {
        auto appId = tryExtractSteamAppId(c.filePath, c.arguments);
        if (!appId.has_value())
            appId = tryExtractSteamAppIdFromFilePath(c.filePath);
        if (!appId.has_value() || *appId <= 0)
            return;

        // Prefer Steam's cached artwork for Steam games.
        //
        // Rationale:
        // - Many Steam shortcuts (Start Menu/Desktop) point to steam.exe and therefore have a "valid" iconPath,
        //   but that icon is typically the generic Steam icon (and may appear as a white/generic icon in our UI).
        // - Steam's librarycache is usually the most reliable way to get a per-game icon/art asset.
        if (!c.iconData.isEmpty())
            return;

        // 1) Best: use Steam-generated desktop .url mapping (appid <-> steam\\games\\<hash>.ico).
        // This produces a crisp icon with correct transparency.
        const QString urlIco = tryResolveSteamIconFromDesktopUrlShortcuts(*appId);
        if (!urlIco.isEmpty())
        {
            c.iconPath = urlIco;
            return;
        }

        // 2) Next: resolve the installed game's exe and extract the embedded icon.
        // This is also crisp and usually has a proper alpha channel.
        const QString exeIcon = tryResolveSteamGameExeForIcon(*appId, steamRootsForCandidate(c), c.name);
        if (!exeIcon.isEmpty())
        {
            c.iconPath = exeIcon;
            return;
        }

        // 3) Fallback: Steam librarycache artwork (often jpg/png; may be blurry and lacks transparency).
        const QByteArray data = tryLoadSteamGameIconData(*appId, steamRootsForCandidate(c));
        if (!data.isEmpty())
            c.iconData = data;
    }

    QString normalizePathLower(QString p)
    {
        p = QDir::fromNativeSeparators(p.trimmed()).toLower();
        while (p.endsWith('/'))
            p.chop(1);
        return p;
    }

    QStringList systemPathPrefixesLower()
    {
        QString winDir = qEnvironmentVariable("WINDIR");
        if (winDir.isEmpty())
            winDir = QStringLiteral("C:\\Windows");
        winDir = normalizePathLower(winDir);

        return {
            winDir,
            winDir + QStringLiteral("/system32"),
            winDir + QStringLiteral("/syswow64"),
            winDir + QStringLiteral("/winsxs"),
        };
    }

    bool isWhitelistedSystemExe(const QString& filePath)
    {
        const QString base = QFileInfo(filePath).fileName().toLower();
        static const QSet<QString> allow = {
            QStringLiteral("calc.exe"),
            QStringLiteral("notepad.exe"),
            QStringLiteral("mspaint.exe"),
            QStringLiteral("snippingtool.exe"),
        };
        return allow.contains(base);
    }

    bool isUnderFilteredSystemPath(const QString& filePath)
    {
        const QString p = normalizePathLower(filePath);
        if (p.isEmpty())
            return false;
        if (isWhitelistedSystemExe(p))
            return false;

        for (const QString& prefix : systemPathPrefixesLower())
        {
            if (p.startsWith(prefix + '/'))
                return true;
        }
        return false;
    }

    QString startMenuUserPrograms()
    {
        const QString appData = qEnvironmentVariable("APPDATA");
        if (appData.isEmpty())
            return QString();
        return QDir::toNativeSeparators(appData + QStringLiteral("\\Microsoft\\Windows\\Start Menu\\Programs"));
    }

    QString startMenuCommonPrograms()
    {
        const QString programData = qEnvironmentVariable("PROGRAMDATA");
        if (programData.isEmpty())
            return QString();
        return QDir::toNativeSeparators(programData + QStringLiteral("\\Microsoft\\Windows\\Start Menu\\Programs"));
    }

    QString publicDesktopPath()
    {
        const QString publicProfile = qEnvironmentVariable("PUBLIC");
        if (publicProfile.isEmpty())
            return QString();
        return QDir::toNativeSeparators(publicProfile + QStringLiteral("\\Desktop"));
    }

    QString baseNameForDisplay(const QString& path)
    {
        QFileInfo fi(path);
        return fi.completeBaseName();
    }

    QString normalizedDisplayName(const QString& name)
    {
        return name.trimmed().toLower();
    }

    bool candidateHasExplicitIcon(const Models::LaunchCandidate& c)
    {
        return !c.iconData.isEmpty() || !c.iconPath.trimmed().isEmpty();
    }

    bool looksLikeUninstallEntry(const QString& name, const QString& filePath)
    {
        const QString n = name.trimmed().toLower();
        const QString fp = filePath.trimmed().toLower();
        if (n.contains(QStringLiteral("卸载")) || n.startsWith(QStringLiteral("uninstall")))
            return true;
        if (fp.contains(QStringLiteral("uninstall")) || fp.contains(QStringLiteral("unins")) || fp.contains(QStringLiteral("uninstaller")))
            return true;
        if (fp.contains(QStringLiteral("\\installer")) || fp.contains(QStringLiteral("\\install")))
            return true;
        if (fp.contains(QStringLiteral("\\setup")) || fp.contains(QStringLiteral("setup.exe")))
            return true;
        return false;
    }

    bool looksLikeUpdateEntry(const QString& name, const QString& filePath)
    {
        const QString n = name.trimmed().toLower();
        const QString fp = filePath.trimmed().toLower();
        if (n.contains(QStringLiteral("更新")) || n.contains(QStringLiteral("update")) || n.contains(QStringLiteral("updater")))
            return true;
        if (fp.contains(QStringLiteral("update")) || fp.contains(QStringLiteral("updater")))
            return true;
        return false;
    }

    bool looksLikeHelpOrDocsEntry(const QString& name, const QString& filePath)
    {
        const QString n = name.trimmed().toLower();
        const QString fp = filePath.trimmed().toLower();
        if (n == QStringLiteral("help") || n == QStringLiteral("voiceaccess"))
            return true;
        if (n.contains(QStringLiteral("帮助")) || n.contains(QStringLiteral("help")))
            return true;
        if (n.contains(QStringLiteral("控制台手册")) || n.contains(QStringLiteral("手册")) || n.contains(QStringLiteral("文档")))
            return true;
        if (fp.endsWith(QStringLiteral(".chm")) || fp.endsWith(QStringLiteral(".hlp")) || fp.endsWith(QStringLiteral(".pdf")) || fp.endsWith(QStringLiteral(".url")))
            return true;
        if (fp.contains(QStringLiteral("\\help\\")) || fp.contains(QStringLiteral("\\documentation\\")) || fp.contains(QStringLiteral("\\docs\\")))
            return true;
        return false;
    }

    bool looksLikeControlPanelEntry(const QString& name, const QString& filePath)
    {
        const QString n = name.trimmed().toLower();
        const QString fp = filePath.trimmed().toLower();
        if (n.contains(QStringLiteral("控制面板")) || n.contains(QStringLiteral("control panel")))
            return true;
        if (fp.endsWith(QStringLiteral(".cpl")) || fp.endsWith(QStringLiteral(".msc")))
            return true;
        if (fp.contains(QStringLiteral("control.exe")))
            return true;
        return false;
    }

    bool looksLikeSystemHostProcess(const QString& name, const QString& filePath)
    {
        Q_UNUSED(name);
        const QString base = QFileInfo(filePath).fileName().toLower();
        static const QSet<QString> blocked = {
            QStringLiteral("svchost.exe"),
            QStringLiteral("dllhost.exe"),
            QStringLiteral("rundll32.exe"),
            QStringLiteral("taskhost.exe"),
            QStringLiteral("taskhostw.exe"),
            QStringLiteral("conhost.exe"),
            QStringLiteral("ctfmon.exe"),
            QStringLiteral("sihost.exe"),
            QStringLiteral("searchapp.exe"),
            QStringLiteral("searchhost.exe"),
            QStringLiteral("startmenuexperiencehost.exe"),
            QStringLiteral("runtimebroker.exe"),
            QStringLiteral("applicationframehost.exe"),
            QStringLiteral("fontdrvhost.exe"),
            QStringLiteral("smartscreen.exe"),
            QStringLiteral("securityhealthservice.exe"),
            QStringLiteral("securityhealthsystray.exe"),
            QStringLiteral("werfault.exe"),
            QStringLiteral("wermgr.exe"),
            QStringLiteral("wmiprvse.exe"),
        };
        return blocked.contains(base);
    }

    bool looksLikeRuntimeOrEnvironmentEntry(const QString& name, const QString& filePath)
    {
        const QString n = name.trimmed().toLower();
        const QString fp = filePath.trimmed().toLower();

        static const QRegularExpression pythonRe(QStringLiteral("^python\\s*\\d+(\\.\\d+)*$"));
        static const QRegularExpression javaRe(QStringLiteral("^(java\\s*\\d+(\\.\\d+)*)|(jdk\\s*\\d+(\\.\\d+)*)|(jre\\s*\\d+(\\.\\d+)*)$"));
        static const QRegularExpression mysqlRe(QStringLiteral("^mysql(\\s|$)"));

        if (n == QStringLiteral("python") || pythonRe.match(n).hasMatch() || n.contains(QStringLiteral("python ")))
            return true;
        if (javaRe.match(n).hasMatch() || n == QStringLiteral("java") || n.contains(QStringLiteral("jdk")) || n.contains(QStringLiteral("jre")))
            return true;
        if (mysqlRe.match(n).hasMatch() || n.contains(QStringLiteral("mariadb")) || n.contains(QStringLiteral("postgresql")))
            return true;
        if (fp.contains(QStringLiteral("\\python")) && fp.contains(QStringLiteral("\\python.exe")))
            return true;
        if (fp.contains(QStringLiteral("\\java")) && (fp.contains(QStringLiteral("java.exe")) || fp.contains(QStringLiteral("javaw.exe"))))
            return true;
        if (fp.contains(QStringLiteral("\\mysql")) || fp.contains(QStringLiteral("\\mariadb")) || fp.contains(QStringLiteral("\\postgres")))
            return true;

        return false;
    }

    bool looksLikeBadDisplayName(const QString& name)
    {
        const QString n = name.trimmed();
        if (n.isEmpty())
            return true;
        if (n.size() > 80)
            return true;
        if (n.contains(QRegularExpression(QStringLiteral("[，。！？]"))))
            return true;
        if (n.startsWith(QStringLiteral("在屏幕上实时显示")))
            return true;
        if (n.startsWith(QStringLiteral("帮助你与电脑交互")))
            return true;
        return false;
    }

    bool isCommonStartMenuSystemSubdir(const QString& lnkPath, const QString& commonRoot)
    {
        const QString rootNorm = QDir::fromNativeSeparators(commonRoot);
        const QString pathNorm = QDir::fromNativeSeparators(lnkPath);
        if (rootNorm.isEmpty() || pathNorm.isEmpty())
            return false;

        QString rel = QDir(rootNorm).relativeFilePath(pathNorm);
        rel = QDir::fromNativeSeparators(rel);
        const QString top = rel.split('/').value(0);
        if (top.compare(QStringLiteral("Administrative Tools"), Qt::CaseInsensitive) == 0)
            return true;
        if (top.compare(QStringLiteral("Windows System"), Qt::CaseInsensitive) == 0)
            return true;
        if (top.compare(QStringLiteral("Startup"), Qt::CaseInsensitive) == 0)
            return true;
        if (top.compare(QStringLiteral("Windows Accessories"), Qt::CaseInsensitive) == 0)
            return true;
        if (top.compare(QStringLiteral("Windows Tools"), Qt::CaseInsensitive) == 0)
            return true;
        return false;
    }
}

QString AppDiscoveryService::makeKey(const Models::LaunchCandidate& c) const
{
    QString fp = c.filePath.trimmed().toLower();
    QString args = c.arguments.trimmed().toLower();
    return fp + QStringLiteral("|") + args;
}

QVector<Models::LaunchCandidate> AppDiscoveryService::discoverStartMenu() const
{
    QVector<Models::LaunchCandidate> out;

    const QString commonRoot = startMenuCommonPrograms();
    const QString userRoot = startMenuUserPrograms();
    const QStringList roots = { userRoot, commonRoot };
    for (const QString& root : roots)
    {
        if (root.isEmpty() || !QDir(root).exists())
            continue;

        QDirIterator it(root, QStringList() << QStringLiteral("*.lnk"), QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext())
        {
            const QString lnk = it.next();
            auto resolved = Utils::resolveShellLink(lnk);
            if (!resolved.has_value())
                continue;
            if (resolved->targetPath.trimmed().isEmpty())
                continue;
            if (!resolved->targetPath.startsWith(QStringLiteral("shell:"), Qt::CaseInsensitive) &&
                !looksLikeUrlScheme(resolved->targetPath) &&
                !QFileInfo(resolved->targetPath).exists())
                continue;

            const bool inSystemSubdir =
                (!userRoot.isEmpty() && isCommonStartMenuSystemSubdir(lnk, userRoot)) ||
                (!commonRoot.isEmpty() && isCommonStartMenuSystemSubdir(lnk, commonRoot));
            if (inSystemSubdir && !isWhitelistedSystemExe(resolved->targetPath))
                continue;

            Models::LaunchCandidate c;
            c.source = Models::LaunchSource::StartMenu;
            c.sourceId = lnk;
            c.filePath = resolved->targetPath.trimmed();
            c.arguments = resolved->arguments.trimmed();
            c.workingDirectory = resolved->workingDirectory.trimmed();
            if (!resolved->iconPath.isEmpty())
                c.iconPath = resolved->iconPath + QStringLiteral(",") + QString::number(resolved->iconIndex);

            QString name = baseNameForDisplay(lnk);
            if (name.isEmpty())
                name = resolved->description.trimmed();
            c.name = name.trimmed();

            // If the shortcut points to a known loader exe (default icon), try upgrading to the real launcher/main exe.
            const QString upgraded = tryUpgradeLoaderExeTarget(c.name, c.filePath, c.workingDirectory, c.iconPath);
            if (!upgraded.isEmpty())
            {
                c.filePath = upgraded;
                // Prefer using the upgraded target as icon source too.
                c.iconPath.clear();
            }

            tryFillSteamIcon(c);
            if (c.iconPath.trimmed().isEmpty() && c.iconData.isEmpty() && !looksLikeUrlScheme(c.filePath))
                c.iconPath = c.filePath;

            out.push_back(std::move(c));
        }
    }

    return out;
}

QVector<Models::LaunchCandidate> AppDiscoveryService::discoverDesktopShortcuts() const
{
    QVector<Models::LaunchCandidate> out;

    const QString root = publicDesktopPath();
    if (!root.isEmpty() && QDir(root).exists())
    {
        QDirIterator it(root, QStringList() << QStringLiteral("*.lnk"), QDir::Files, QDirIterator::NoIteratorFlags);
        while (it.hasNext())
        {
            const QString lnk = it.next();
            auto resolved = Utils::resolveShellLink(lnk);
            if (!resolved.has_value())
                continue;
            if (resolved->targetPath.trimmed().isEmpty())
                continue;
            if (!resolved->targetPath.startsWith(QStringLiteral("shell:"), Qt::CaseInsensitive) &&
                !looksLikeUrlScheme(resolved->targetPath) &&
                !QFileInfo(resolved->targetPath).exists())
                continue;

            Models::LaunchCandidate c;
            c.source = Models::LaunchSource::DesktopShortcut;
            c.sourceId = lnk;
            c.filePath = resolved->targetPath.trimmed();
            c.arguments = resolved->arguments.trimmed();
            c.workingDirectory = resolved->workingDirectory.trimmed();
            if (!resolved->iconPath.isEmpty())
                c.iconPath = resolved->iconPath + QStringLiteral(",") + QString::number(resolved->iconIndex);

            QString name = baseNameForDisplay(lnk);
            if (name.isEmpty())
                name = resolved->description.trimmed();
            c.name = name.trimmed();

            const QString upgraded = tryUpgradeLoaderExeTarget(c.name, c.filePath, c.workingDirectory, c.iconPath);
            if (!upgraded.isEmpty())
            {
                c.filePath = upgraded;
                c.iconPath.clear();
            }

            tryFillSteamIcon(c);
            if (c.iconPath.trimmed().isEmpty() && c.iconData.isEmpty() && !looksLikeUrlScheme(c.filePath))
                c.iconPath = c.filePath;

            out.push_back(std::move(c));
        }
    }

    return out;
}

QVector<Models::LaunchCandidate> AppDiscoveryService::discoverUwpAppsFolder() const
{
    QVector<Models::LaunchCandidate> out = Utils::enumerateUwpAppsFolder();
    for (auto& c : out)
    {
        const QString upgraded = tryUpgradeLoaderExeTarget(c.name, c.filePath, c.workingDirectory, c.iconPath);
        if (!upgraded.isEmpty())
        {
            c.filePath = upgraded;
            c.iconPath.clear();
        }
        tryFillSteamIcon(c);
    }
    return out;
}

QVector<Models::LaunchCandidate> AppDiscoveryService::discoverRegistry() const
{
    QVector<Models::LaunchCandidate> out;
    out = Utils::enumerateRegistryAppPaths();
    out += Utils::enumerateRegistryUninstall();

    for (auto& c : out)
    {
        const QString upgraded = tryUpgradeLoaderExeTarget(c.name, c.filePath, c.workingDirectory, c.iconPath);
        if (!upgraded.isEmpty())
        {
            c.filePath = upgraded;
            c.iconPath.clear();
        }
        tryFillSteamIcon(c);
        if (c.iconPath.trimmed().isEmpty() && c.iconData.isEmpty() && !looksLikeUrlScheme(c.filePath))
            c.iconPath = c.filePath;
    }
    return out;
}

QVector<Models::LaunchCandidate> AppDiscoveryService::discoverShellPlaces() const
{
    QVector<Models::LaunchCandidate> out;

    auto add = [&](const QString& name, const QString& target, const QString& id)
    {
        Models::LaunchCandidate c;
        c.name = name;
        c.filePath = target;
        c.source = Models::LaunchSource::ShellPlace;
        c.sourceId = id;
        out.push_back(std::move(c));
    };

    // Common "desktop places" that are not regular executables.
    add(QStringLiteral("回收站"), QStringLiteral("shell:RecycleBinFolder"), QStringLiteral("recyclebin"));
    add(QStringLiteral("此电脑"), QStringLiteral("shell:MyComputerFolder"), QStringLiteral("mycomputer"));
    add(QStringLiteral("控制面板"), QStringLiteral("shell:ControlPanelFolder"), QStringLiteral("controlpanel"));
    add(QStringLiteral("网络"), QStringLiteral("shell:NetworkPlacesFolder"), QStringLiteral("network"));

    return out;
}

QVector<Models::LaunchCandidate> AppDiscoveryService::discoverAll() const
{
    QVector<Models::LaunchCandidate> merged;
    QHash<QString, int> indexByKey;

    auto appendUnique = [&](QVector<Models::LaunchCandidate> list)
    {
        for (auto& c : list)
        {
            const QString key = makeKey(c);
            if (key.isEmpty())
                continue;

            if (!indexByKey.contains(key))
            {
                indexByKey.insert(key, merged.size());
                merged.push_back(std::move(c));
                continue;
            }

            int idx = indexByKey.value(key);
            if (idx < 0 || idx >= merged.size())
                continue;

            Models::LaunchCandidate& existing = merged[idx];
            if (existing.name.isEmpty() && !c.name.isEmpty())
                existing.name = c.name;
            if (existing.iconPath.isEmpty() && !c.iconPath.isEmpty())
                existing.iconPath = c.iconPath;
            if (existing.iconData.isEmpty() && !c.iconData.isEmpty())
                existing.iconData = c.iconData;
            if (existing.workingDirectory.isEmpty() && !c.workingDirectory.isEmpty())
                existing.workingDirectory = c.workingDirectory;
        }
    };

    appendUnique(discoverDesktopShortcuts());
    appendUnique(discoverStartMenu());
    appendUnique(discoverUwpAppsFolder());
    appendUnique(discoverRegistry());
    appendUnique(discoverShellPlaces());

    QVector<Models::LaunchCandidate> filtered;
    filtered.reserve(merged.size());
    for (auto& c : merged)
    {
        if (c.filePath.trimmed().isEmpty())
            continue;

        // "Shell places" are intentionally user-facing (Recycle Bin/This PC/etc). Do not apply the usual system-entry filters.
        if (c.source == Models::LaunchSource::ShellPlace)
        {
            filtered.push_back(std::move(c));
            continue;
        }

        if (c.source != Models::LaunchSource::UwpAppsFolder && isUnderFilteredSystemPath(c.filePath))
            continue;
        if (looksLikeSystemHostProcess(c.name, c.filePath))
            continue;
        if (looksLikeControlPanelEntry(c.name, c.filePath))
            continue;
        if (looksLikeUninstallEntry(c.name, c.filePath))
            continue;
        if (looksLikeUpdateEntry(c.name, c.filePath))
            continue;
        if (looksLikeHelpOrDocsEntry(c.name, c.filePath))
            continue;
        if (looksLikeRuntimeOrEnvironmentEntry(c.name, c.filePath))
            continue;
        if (looksLikeBadDisplayName(c.name))
            continue;
        filtered.push_back(std::move(c));
    }

    QHash<QString, bool> hasExplicitIconByName;
    for (const auto& c : filtered)
    {
        const QString nameKey = normalizedDisplayName(c.name);
        if (nameKey.isEmpty())
            continue;
        if (candidateHasExplicitIcon(c))
            hasExplicitIconByName.insert(nameKey, true);
        else if (!hasExplicitIconByName.contains(nameKey))
            hasExplicitIconByName.insert(nameKey, false);
    }

    QVector<Models::LaunchCandidate> finalCandidates;
    finalCandidates.reserve(filtered.size());
    for (auto& c : filtered)
    {
        const QString nameKey = normalizedDisplayName(c.name);
        if (!nameKey.isEmpty() &&
            hasExplicitIconByName.value(nameKey, false) &&
            !candidateHasExplicitIcon(c))
        {
            continue;
        }

        finalCandidates.push_back(std::move(c));
    }

    return finalCandidates;
}
