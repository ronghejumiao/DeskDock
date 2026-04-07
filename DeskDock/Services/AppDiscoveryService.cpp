#include "Services/AppDiscoveryService.h"
#include "Utils/ShellLinkResolver.h"
#include "Utils/UwpAppsEnumerator.h"
#include "Utils/RegistryAppsEnumerator.h"

#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QHash>
#include <QRegularExpression>
#include <QSet>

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
            if (!resolved->targetPath.startsWith(QStringLiteral("shell:"), Qt::CaseInsensitive) && !QFileInfo(resolved->targetPath).exists())
                continue;

            const bool inSystemSubdir =
                (!userRoot.isEmpty() && isCommonStartMenuSystemSubdir(lnk, userRoot)) ||
                (!commonRoot.isEmpty() && isCommonStartMenuSystemSubdir(lnk, commonRoot));
            if (inSystemSubdir && !isWhitelistedSystemExe(resolved->targetPath))
                continue;

            Models::LaunchCandidate c;
            c.source = Models::LaunchSource::StartMenu;
            c.sourceId = lnk;
            c.filePath = lnk;
            c.arguments.clear();
            c.workingDirectory.clear();
            if (!resolved->iconPath.isEmpty())
                c.iconPath = resolved->iconPath + QStringLiteral(",") + QString::number(resolved->iconIndex);

            QString name = baseNameForDisplay(lnk);
            if (name.isEmpty())
                name = resolved->description.trimmed();
            c.name = name.trimmed();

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
            if (!resolved->targetPath.startsWith(QStringLiteral("shell:"), Qt::CaseInsensitive) && !QFileInfo(resolved->targetPath).exists())
                continue;

            Models::LaunchCandidate c;
            c.source = Models::LaunchSource::DesktopShortcut;
            c.sourceId = lnk;
            c.filePath = lnk;
            c.arguments.clear();
            c.workingDirectory.clear();
            if (!resolved->iconPath.isEmpty())
                c.iconPath = resolved->iconPath + QStringLiteral(",") + QString::number(resolved->iconIndex);

            QString name = baseNameForDisplay(lnk);
            if (name.isEmpty())
                name = resolved->description.trimmed();
            c.name = name.trimmed();

            out.push_back(std::move(c));
        }
    }

    return out;
}

QVector<Models::LaunchCandidate> AppDiscoveryService::discoverUwpAppsFolder() const
{
    return Utils::enumerateUwpAppsFolder();
}

QVector<Models::LaunchCandidate> AppDiscoveryService::discoverRegistry() const
{
    QVector<Models::LaunchCandidate> out;
    out = Utils::enumerateRegistryAppPaths();
    out += Utils::enumerateRegistryUninstall();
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
            if (existing.workingDirectory.isEmpty() && !c.workingDirectory.isEmpty())
                existing.workingDirectory = c.workingDirectory;
        }
    };

    appendUnique(discoverDesktopShortcuts());
    appendUnique(discoverStartMenu());
    appendUnique(discoverUwpAppsFolder());
    appendUnique(discoverRegistry());

    QVector<Models::LaunchCandidate> filtered;
    filtered.reserve(merged.size());
    for (auto& c : merged)
    {
        if (c.filePath.trimmed().isEmpty())
            continue;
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
