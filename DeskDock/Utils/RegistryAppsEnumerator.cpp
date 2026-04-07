#include "Utils/RegistryAppsEnumerator.h"

#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QRegularExpression>
#include <QSet>
#include <QSettings>

namespace
{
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
            QStringLiteral("notepad.exe"),
            QStringLiteral("mspaint.exe"),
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

    QString normalizeExePath(QString p)
    {
        p = p.trimmed();
        if (p.size() >= 2 && p.startsWith('"') && p.endsWith('"'))
            p = p.mid(1, p.size() - 2);
        p = QDir::fromNativeSeparators(p);
        return QDir::toNativeSeparators(p);
    }

    QString unquote(QString s)
    {
        s = s.trimmed();
        if (s.size() >= 2 && s.startsWith('"') && s.endsWith('"'))
            return s.mid(1, s.size() - 2);
        return s;
    }

    bool splitIconLocation(const QString& raw, QString& outPath, int& outIndex)
    {
        QString s = raw.trimmed();
        if (s.isEmpty())
            return false;

        s = unquote(s);

        int commaIndex = -1;
        bool inQuotes = false;
        for (int i = 0; i < s.size(); ++i)
        {
            const QChar ch = s[i];
            if (ch == '"')
                inQuotes = !inQuotes;
            if (!inQuotes && ch == ',')
            {
                commaIndex = i;
                break;
            }
        }

        QString pathPart = s;
        QString indexPart;
        if (commaIndex >= 0)
        {
            pathPart = s.left(commaIndex).trimmed();
            indexPart = s.mid(commaIndex + 1).trimmed();
        }

        pathPart = unquote(pathPart);
        if (pathPart.isEmpty())
            return false;

        outIndex = 0;
        if (!indexPart.isEmpty())
        {
            bool ok = false;
            int val = indexPart.toInt(&ok);
            if (ok)
                outIndex = val;
        }

        outPath = normalizeExePath(pathPart);
        return true;
    }

    bool extractExecutableFromCommandLine(const QString& raw, QString& outExePath, QString& outArgs)
    {
        QString s = raw.trimmed();
        if (s.isEmpty())
            return false;

        QString exe;
        QString args;

        if (s.startsWith('"'))
        {
            int end = s.indexOf('"', 1);
            if (end < 0)
                return false;
            exe = s.mid(1, end - 1);
            args = s.mid(end + 1).trimmed();
        }
        else
        {
            int space = s.indexOf(QRegularExpression(QStringLiteral("\\s")));
            if (space < 0)
            {
                exe = s;
                args = QString();
            }
            else
            {
                exe = s.left(space);
                args = s.mid(space + 1).trimmed();
            }
        }

        exe = normalizeExePath(exe);
        if (exe.isEmpty())
            return false;

        outExePath = exe;
        outArgs = args;
        return true;
    }

    QString safeDisplayName(const QString& displayName, const QString& fallbackPathOrKey)
    {
        const QString dn = displayName.trimmed();
        if (!dn.isEmpty())
            return dn;
        QFileInfo fi(fallbackPathOrKey);
        if (fi.exists())
            return fi.completeBaseName();
        return QFileInfo(fallbackPathOrKey).completeBaseName();
    }

    QVector<QString> registryRootsAppPaths()
    {
        return {
            QStringLiteral("HKEY_CURRENT_USER\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\App Paths"),
            QStringLiteral("HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\App Paths"),
            QStringLiteral("HKEY_LOCAL_MACHINE\\SOFTWARE\\WOW6432Node\\Microsoft\\Windows\\CurrentVersion\\App Paths"),
        };
    }

    QVector<QString> registryRootsUninstall()
    {
        return {
            QStringLiteral("HKEY_CURRENT_USER\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall"),
            QStringLiteral("HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall"),
            QStringLiteral("HKEY_LOCAL_MACHINE\\SOFTWARE\\WOW6432Node\\Microsoft\\Windows\\CurrentVersion\\Uninstall"),
        };
    }

    QString qsettingsDefaultValueKey()
    {
        return QStringLiteral(".");
    }

    bool looksLikeUninstallerName(const QString& name)
    {
        const QString n = name.trimmed().toLower();
        if (n.startsWith(QStringLiteral("卸载")) || n.startsWith(QStringLiteral("uninstall")))
            return true;
        if (n.contains(QStringLiteral("卸载")))
            return true;
        return false;
    }

    bool looksLikeUninstallerPath(const QString& exePath)
    {
        const QString p = exePath.trimmed().toLower();
        if (p.contains(QStringLiteral("uninstall")) || p.contains(QStringLiteral("unins")) || p.contains(QStringLiteral("uninstaller")))
            return true;
        if (p.contains(QStringLiteral("\\installer")) || p.contains(QStringLiteral("\\install")))
            return true;
        if (p.contains(QStringLiteral("\\setup")) || p.endsWith(QStringLiteral("\\setup.exe")) || p.endsWith(QStringLiteral("setup.exe")))
            return true;
        if (p.contains(QStringLiteral("\\updater")) || p.contains(QStringLiteral("update.exe")))
            return true;
        return false;
    }
}

QVector<Models::LaunchCandidate> Utils::enumerateRegistryAppPaths()
{
    QVector<Models::LaunchCandidate> out;

    for (const QString& root : registryRootsAppPaths())
    {
        QSettings settings(root, QSettings::NativeFormat);
        const QStringList groups = settings.childGroups();
        for (const QString& group : groups)
        {
            settings.beginGroup(group);
            const QString rawExe = settings.value(qsettingsDefaultValueKey()).toString();
            const QString pathValue = settings.value(QStringLiteral("Path")).toString();
            settings.endGroup();

            QString exePath = normalizeExePath(rawExe);
            if (exePath.isEmpty())
                continue;

            QFileInfo exeFi(exePath);
            if (!exeFi.exists())
                continue;
            if (isUnderFilteredSystemPath(exeFi.absoluteFilePath()))
                continue;

            Models::LaunchCandidate c;
            c.source = Models::LaunchSource::RegistryAppPaths;
            c.sourceId = root + QStringLiteral("\\") + group;
            c.filePath = QDir::toNativeSeparators(exeFi.absoluteFilePath());
            c.workingDirectory = QDir::toNativeSeparators(exeFi.absolutePath());
            c.iconPath = c.filePath;
            c.name = safeDisplayName(QString(), group);

            if (!pathValue.trimmed().isEmpty())
            {
                const QString maybeDir = QDir::toNativeSeparators(QDir::fromNativeSeparators(pathValue.trimmed()));
                if (QDir(maybeDir).exists())
                    c.workingDirectory = maybeDir;
            }

            out.push_back(std::move(c));
        }
    }

    return out;
}

QVector<Models::LaunchCandidate> Utils::enumerateRegistryUninstall()
{
    QVector<Models::LaunchCandidate> out;

    for (const QString& root : registryRootsUninstall())
    {
        QSettings settings(root, QSettings::NativeFormat);
        const QStringList groups = settings.childGroups();
        for (const QString& group : groups)
        {
            settings.beginGroup(group);
            const QString displayName = settings.value(QStringLiteral("DisplayName")).toString();
            const QString displayIcon = settings.value(QStringLiteral("DisplayIcon")).toString();
            const QString installLocation = settings.value(QStringLiteral("InstallLocation")).toString();
            const int systemComponent = settings.value(QStringLiteral("SystemComponent"), 0).toInt();
            const QString releaseType = settings.value(QStringLiteral("ReleaseType")).toString();
            settings.endGroup();

            if (systemComponent == 1)
                continue;
            if (releaseType.compare(QStringLiteral("Update"), Qt::CaseInsensitive) == 0)
                continue;
            if (displayName.trimmed().isEmpty())
                continue;
            if (displayName.trimmed().isEmpty() && displayIcon.trimmed().isEmpty())
                continue;
            if (displayIcon.trimmed().isEmpty() && installLocation.trimmed().isEmpty())
                continue;
            if (looksLikeUninstallerName(displayName))
                continue;

            QString iconPath;
            int iconIndex = 0;
            splitIconLocation(displayIcon, iconPath, iconIndex);

            QString exePath;
            QString args;
            if (!iconPath.isEmpty())
                extractExecutableFromCommandLine(QStringLiteral("\"") + iconPath + QStringLiteral("\""), exePath, args);

            QFileInfo exeFi(exePath);
            if (!exeFi.exists() || exeFi.suffix().toLower() != QStringLiteral("exe"))
                continue;
            if (isUnderFilteredSystemPath(exeFi.absoluteFilePath()))
                continue;
            if (looksLikeUninstallerPath(exeFi.absoluteFilePath()))
                continue;

            Models::LaunchCandidate c;
            c.source = Models::LaunchSource::RegistryUninstall;
            c.sourceId = root + QStringLiteral("\\") + group;
            c.name = safeDisplayName(displayName, exePath);
            c.filePath = QDir::toNativeSeparators(exeFi.absoluteFilePath());
            c.iconPath = c.filePath + QStringLiteral(",") + QString::number(iconIndex);

            const QString installDir = QDir::toNativeSeparators(QDir::fromNativeSeparators(installLocation.trimmed()));
            if (!installDir.isEmpty() && QDir(installDir).exists())
                c.workingDirectory = installDir;
            else
                c.workingDirectory = QDir::toNativeSeparators(exeFi.absolutePath());

            out.push_back(std::move(c));
        }
    }

    return out;
}
