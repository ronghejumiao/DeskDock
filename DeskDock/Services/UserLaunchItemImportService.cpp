#include "Services/UserLaunchItemImportService.h"
#include "Utils/ShellLinkResolver.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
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
            Models::LaunchItem item = buildFromPath(
                fullPath,
                nameOverride.isEmpty() ? resolved->description : nameOverride,
                argumentsOverride,
                workingDirectoryOverride,
                iconPathOverride.isEmpty()
                    ? (resolved->iconPath.isEmpty() ? fullPath
                                                    : (resolved->iconPath + QStringLiteral(",") + QString::number(resolved->iconIndex)))
                    : iconPathOverride);
            return item;
        }
    }

    return buildFromPath(fullPath, nameOverride, argumentsOverride, workingDirectoryOverride, iconPathOverride);
}
