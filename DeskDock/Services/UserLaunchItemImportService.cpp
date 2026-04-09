#include "Services/UserLaunchItemImportService.h"
#include "Utils/ShellLinkResolver.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QDirIterator>
#include <QRegularExpression>
#include <QSettings>
#include <QUrl>

namespace
{
    QString normalizeExistingPath(const QString& p)
    {
        QFileInfo fi(p);
        if (!fi.exists())
            return QString();
        return QDir::toNativeSeparators(fi.absoluteFilePath());
    }

    QString defaultNameForPath(const QString& p)
    {
        QFileInfo fi(p);
        if (fi.isDir())
            return fi.fileName();
        return fi.completeBaseName();
    }

    bool looksLikeUrl(const QString& s)
    {
        const QString trimmed = s.trimmed();
        static const QRegularExpression windowsPath(QStringLiteral(R"(^[a-zA-Z]:[\\/])"));
        if (windowsPath.match(trimmed).hasMatch())
            return false;
        const QUrl url(trimmed);
        if (!url.isValid())
            return false;
        if (url.isLocalFile())
            return false;
        return !url.scheme().isEmpty();
    }

    QString expandEnvironmentVariables(const QString& input)
    {
        QString out = input;
        static const QRegularExpression re(QStringLiteral("%([^%]+)%"));
        QRegularExpressionMatch match;
        int offset = 0;
        while ((match = re.match(out, offset)).hasMatch())
        {
            const QString key = match.captured(1);
            const QString value = qEnvironmentVariable(key.toUtf8().constData());
            out.replace(match.capturedStart(0), match.capturedLength(0), value);
            offset = match.capturedStart(0) + value.size();
        }
        return out;
    }

    struct ParsedCommand
    {
        QString path;
        QString args;
    };

    std::optional<ParsedCommand> trySplitPathAndArgs(const QString& input)
    {
        const QString s = input.trimmed();
        if (s.isEmpty())
            return std::nullopt;

        // Quoted path: "C:\Program Files\App\App.exe" --foo
        if (s.startsWith('"'))
        {
            const int end = s.indexOf('"', 1);
            if (end > 1)
            {
                ParsedCommand out;
                out.path = s.mid(1, end - 1).trimmed();
                out.args = s.mid(end + 1).trimmed();
                if (!out.path.isEmpty())
                    return out;
            }
        }

        // Unquoted path: C:\Tools\App.exe --foo
        int i = 0;
        while (i < s.size() && !s[i].isSpace())
            ++i;
        if (i <= 0 || i >= s.size())
            return std::nullopt;

        ParsedCommand out;
        out.path = s.left(i).trimmed();
        out.args = s.mid(i).trimmed();
        if (out.path.isEmpty())
            return std::nullopt;
        return out;
    }

    Models::LaunchItem buildFromUrl(
        const QString& url,
        const QString& nameOverride,
        const QString& workingDirectoryOverride,
        const QString& iconPathOverride)
    {
        Models::LaunchItem item;
        item.filePath = url.trimmed();
        item.name = nameOverride.trimmed();
        if (item.name.isEmpty())
            item.name = item.filePath;
        item.workingDirectory = workingDirectoryOverride.trimmed();
        item.iconPath = iconPathOverride.trimmed();
        item.createdAt = QDateTime::currentDateTimeUtc();
        item.updatedAt = QDateTime::currentDateTimeUtc();
        return item;
    }

    Models::LaunchItem buildFromPath(
        const QString& path,
        const QString& nameOverride,
        const QString& argumentsOverride,
        const QString& workingDirectoryOverride,
        const QString& iconPathOverride)
    {
        Models::LaunchItem item;

        const QString full = normalizeExistingPath(path);
        item.filePath = full;
        item.arguments = argumentsOverride.trimmed();

        QString name = nameOverride.trimmed();
        if (name.isEmpty())
            name = defaultNameForPath(full);
        item.name = name;

        QString cwd = workingDirectoryOverride.trimmed();
        if (cwd.isEmpty())
        {
            QFileInfo fi(full);
            if (fi.isDir())
                cwd = full;
            else
                cwd = QDir::toNativeSeparators(fi.absolutePath());
        }
        item.workingDirectory = cwd;

        QString icon = iconPathOverride.trimmed();
        if (icon.isEmpty())
            icon = full;
        item.iconPath = icon;

        item.createdAt = QDateTime::currentDateTimeUtc();
        item.updatedAt = QDateTime::currentDateTimeUtc();
        return item;
    }

    QString steamInstallPathFromRegistry()
    {
        QSettings s(QStringLiteral("HKEY_CURRENT_USER\\Software\\Valve\\Steam"), QSettings::NativeFormat);
        QString p = s.value(QStringLiteral("SteamPath")).toString().trimmed();
        if (p.isEmpty())
            p = s.value(QStringLiteral("InstallPath")).toString().trimmed();
        if (p.isEmpty())
            return QString();
        QFileInfo fi(p);
        if (!fi.exists())
            return QString();
        return QDir::toNativeSeparators(fi.absoluteFilePath());
    }

    QString steamInstallPathFallback()
    {
        const QString pf86 = qEnvironmentVariable("ProgramFiles(x86)");
        if (!pf86.isEmpty())
        {
            const QString p = QDir::toNativeSeparators(pf86 + QStringLiteral("\\Steam"));
            if (QFileInfo(p).exists())
                return p;
        }
        const QString pf = qEnvironmentVariable("ProgramFiles");
        if (!pf.isEmpty())
        {
            const QString p = QDir::toNativeSeparators(pf + QStringLiteral("\\Steam"));
            if (QFileInfo(p).exists())
                return p;
        }
        return QString();
    }

    QByteArray tryLoadSteamIconDataFromRoot(const QString& steamRoot, int appId)
    {
        if (steamRoot.trimmed().isEmpty() || appId <= 0)
            return {};

        const QString cacheBase = QDir::toNativeSeparators(steamRoot + QStringLiteral("\\appcache\\librarycache"));
        QDir base(cacheBase);
        if (!base.exists())
            return {};

        const QString id = QString::number(appId);

        // Legacy layout: <appid>_icon.jpg/png in librarycache root.
        const QStringList legacy = {
            id + QStringLiteral("_icon.jpg"),
            id + QStringLiteral("_icon.png"),
            id + QStringLiteral("_logo.png"),
            id + QStringLiteral("_logo.jpg"),
        };
        for (const auto& name : legacy)
        {
            QFile f(base.filePath(name));
            if (!f.exists())
                continue;
            if (!f.open(QIODevice::ReadOnly))
                continue;
            const QByteArray bytes = f.readAll();
            if (!bytes.isEmpty())
                return bytes;
        }

        // Newer layout: appcache\librarycache\<appid>\*.{png,jpg}
        QDir idDir(base.filePath(id));
        if (!idDir.exists())
            return {};

        // Steam often stores a small icon as a hashed filename (40 hex chars).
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

        // Fallback: first png/jpg in that folder (covers hashed jpg like you reported).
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

    std::optional<QByteArray> tryLoadSteamLibraryCacheIconFromExePath(const QString& absoluteFilePath)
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

        const QString libraryRoot = QDir::toNativeSeparators(p.left(idx));
        const QString steamapps = QDir::toNativeSeparators(libraryRoot + QStringLiteral("\\steamapps"));
        QDir steamappsDir(steamapps);
        if (!steamappsDir.exists())
            return std::nullopt;

        static const QRegularExpression appIdRe(
            QStringLiteral("^appmanifest_([0-9]+)\\.acf$"),
            QRegularExpression::CaseInsensitiveOption);
        static const QRegularExpression installdirRe(
            QStringLiteral("\"installdir\"\\s*\"([^\"]+)\""),
            QRegularExpression::CaseInsensitiveOption);
        static const QRegularExpression launcherRe(
            QStringLiteral("\"LauncherPath\"\\s*\"([^\"]+)\""),
            QRegularExpression::CaseInsensitiveOption);

        const QFileInfoList manifests =
            steamappsDir.entryInfoList(QStringList() << QStringLiteral("appmanifest_*.acf"), QDir::Files | QDir::NoDotAndDotDot);

        const QString installKey = installDir.trimmed().toLower();

        QString steamRootFromLauncher;
        int appId = 0;

        for (const auto& fi : manifests)
        {
            const auto m = appIdRe.match(fi.fileName());
            if (!m.hasMatch())
                continue;

            QFile f(fi.absoluteFilePath());
            if (!f.open(QIODevice::ReadOnly))
                continue;

            const QString text = QString::fromUtf8(f.readAll());
            const auto mi = installdirRe.match(text);
            if (!mi.hasMatch())
                continue;

            const QString dir = mi.captured(1).trimmed();
            if (dir.toLower() != installKey)
                continue;

            bool ok = false;
            appId = m.captured(1).toInt(&ok);
            if (!ok || appId <= 0)
                return std::nullopt;

            const auto ml = launcherRe.match(text);
            if (ml.hasMatch())
            {
                const QString launcherPath = QDir::toNativeSeparators(ml.captured(1).trimmed());
                if (!launcherPath.isEmpty())
                {
                    QFileInfo lfi(launcherPath);
                    steamRootFromLauncher = lfi.exists() ? QDir::toNativeSeparators(lfi.absolutePath()) : QFileInfo(launcherPath).absolutePath();
                }
            }

            break;
        }

        if (appId <= 0)
            return std::nullopt;

        // Steam root can be on a different drive from the library. Try multiple sources.
        QStringList steamRoots;
        if (!steamRootFromLauncher.trimmed().isEmpty())
            steamRoots.push_back(steamRootFromLauncher);
        const QString regRoot = steamInstallPathFromRegistry();
        if (!regRoot.isEmpty())
            steamRoots.push_back(regRoot);
        const QString fallbackRoot = steamInstallPathFallback();
        if (!fallbackRoot.isEmpty())
            steamRoots.push_back(fallbackRoot);
        steamRoots.removeDuplicates();

        for (const auto& root : steamRoots)
        {
            const QByteArray bytes = tryLoadSteamIconDataFromRoot(root, appId);
            if (!bytes.isEmpty())
                return bytes;
        }

        return std::nullopt;
    }

    void tryFillSteamIconDataIfNeeded(Models::LaunchItem& item)
    {
        if (!item.iconData.isEmpty())
            return;

        const QString fp = item.filePath.trimmed();
        if (fp.isEmpty())
            return;

        QFileInfo fi(fp);
        if (!fi.exists() || !fi.isFile())
            return;

        auto data = tryLoadSteamLibraryCacheIconFromExePath(fi.absoluteFilePath());
        if (data.has_value() && !data->isEmpty())
            item.iconData = *data;
    }
}

std::optional<Models::LaunchItem> UserLaunchItemImportService::tryCreateFromUserInput(
    const QString& pathOrUrl,
    const QString& nameOverride,
    const QString& argumentsOverride,
    const QString& workingDirectoryOverride,
    const QString& iconPathOverride) const
{
    const QString input = pathOrUrl.trimmed();
    if (input.isEmpty())
        return std::nullopt;

    QString normalized = input;
    if (normalized.size() >= 2 && normalized.startsWith('"') && normalized.endsWith('"'))
        normalized = normalized.mid(1, normalized.size() - 2);
    normalized = expandEnvironmentVariables(normalized);

    if (looksLikeUrl(normalized))
        return buildFromUrl(normalized, nameOverride, workingDirectoryOverride, iconPathOverride);

    QString parsedArgs;
    if (argumentsOverride.trimmed().isEmpty())
    {
        auto split = trySplitPathAndArgs(normalized);
        if (split.has_value())
        {
            QFileInfo fi(split->path);
            if (!fi.exists())
            {
                const QUrl url(split->path);
                if (url.isValid() && url.isLocalFile())
                    fi = QFileInfo(url.toLocalFile());
            }

            if (fi.exists())
            {
                parsedArgs = split->args;
                normalized = split->path;
            }
        }
    }

    QFileInfo fi(normalized);
    if (!fi.exists())
    {
        const QUrl url(normalized);
        if (url.isValid() && url.isLocalFile())
        {
            fi = QFileInfo(url.toLocalFile());
        }
    }

    if (!fi.exists())
        return std::nullopt;

    const QString fullPath = QDir::toNativeSeparators(fi.absoluteFilePath());
    if (fi.isFile() && fi.suffix().compare(QStringLiteral("lnk"), Qt::CaseInsensitive) == 0)
    {
        auto resolved = Utils::resolveShellLink(fullPath);
        if (resolved.has_value())
        {
            // Prefer using the resolved target path rather than the .lnk itself.
            // This removes the shortcut overlay icon and typically yields a sharper icon.
            const QString target = resolved->targetPath.trimmed();
            if (!target.isEmpty())
            {
                const QString name = nameOverride.isEmpty() ? resolved->description : nameOverride;
                const QString args = argumentsOverride.trimmed().isEmpty() ? resolved->arguments : argumentsOverride;
                const QString cwd = workingDirectoryOverride.trimmed().isEmpty() ? resolved->workingDirectory : workingDirectoryOverride;
                const QString icon = iconPathOverride.isEmpty()
                    ? (resolved->iconPath.isEmpty() ? target
                                                    : (resolved->iconPath + QStringLiteral(",") + QString::number(resolved->iconIndex)))
                    : iconPathOverride;

                Models::LaunchItem item;
                if (looksLikeUrl(target))
                {
                    item = buildFromUrl(target, name, cwd, icon);
                    item.arguments = args.trimmed();
                }
                else
                {
                    item = buildFromPath(target, name, args, cwd, icon);
                }

                tryFillSteamIconDataIfNeeded(item);
                return item;
            }
        }
    }

    const QString effectiveArgs = argumentsOverride.trimmed().isEmpty() ? parsedArgs : argumentsOverride;
    Models::LaunchItem item = buildFromPath(fullPath, nameOverride, effectiveArgs, workingDirectoryOverride, iconPathOverride);
    tryFillSteamIconDataIfNeeded(item);
    return item;
}
