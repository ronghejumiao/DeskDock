#include "Services/LocalLrcLyricsProvider.h"

#include <algorithm>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSet>
#include <QStandardPaths>
#include <QTimer>

namespace
{
    QString sanitizeFileComponent(QString value)
    {
        value = value.trimmed();
        value.replace(QRegularExpression(QStringLiteral(R"([\\/:*?"<>|])")), QStringLiteral("_"));
        return value;
    }

    QStringList candidateBaseNames(const NowPlayingLyricsRequest& request)
    {
        QSet<QString> unique;
        auto add = [&unique](const QString& base)
        {
            const QString trimmed = sanitizeFileComponent(base);
            if (!trimmed.isEmpty())
                unique.insert(trimmed);
        };

        add(QStringLiteral("%1 - %2").arg(request.artist.trimmed(), request.title.trimmed()));
        add(QStringLiteral("%1-%2").arg(request.artist.trimmed(), request.title.trimmed()));
        add(request.title);
        add(QStringLiteral("%1 - %2 - %3").arg(request.artist.trimmed(), request.album.trimmed(), request.title.trimmed()));
        return unique.values();
    }

    QStringList candidateDirectories()
    {
        QStringList dirs;
        const QString appData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        const QString music = QStandardPaths::writableLocation(QStandardPaths::MusicLocation);
        const QString documents = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
        const QString localAppData = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
        const QString envLocalAppData = qEnvironmentVariable("LOCALAPPDATA");

        if (!appData.isEmpty())
        {
            dirs << QDir(appData).filePath(QStringLiteral("lyrics"));
            dirs << QDir(appData).filePath(QStringLiteral("now_playing_lyrics"));
        }
        if (!localAppData.isEmpty())
        {
            dirs << QDir(localAppData).filePath(QStringLiteral("lyrics"));
            dirs << QDir(localAppData).filePath(QStringLiteral("Netease/CloudMusic/Cache/Lyric"));
            dirs << QDir(localAppData).filePath(QStringLiteral("Netease/CloudMusic/Cache/Lyrics"));
            dirs << QDir(localAppData).filePath(QStringLiteral("Netease/CloudMusic/Lyric"));
            dirs << QDir(localAppData).filePath(QStringLiteral("NetEase/CloudMusic/Cache/Lyric"));
            dirs << QDir(localAppData).filePath(QStringLiteral("NetEase/CloudMusic/Cache/Lyrics"));
            dirs << QDir(localAppData).filePath(QStringLiteral("NetEase/CloudMusic/Lyric"));
        }
        if (!envLocalAppData.isEmpty())
        {
            dirs << QDir(envLocalAppData).filePath(QStringLiteral("Netease/CloudMusic/Cache/Lyric"));
            dirs << QDir(envLocalAppData).filePath(QStringLiteral("Netease/CloudMusic/Cache/Lyrics"));
            dirs << QDir(envLocalAppData).filePath(QStringLiteral("NetEase/CloudMusic/Cache/Lyric"));
            dirs << QDir(envLocalAppData).filePath(QStringLiteral("NetEase/CloudMusic/Cache/Lyrics"));
        }
        if (!music.isEmpty())
        {
            dirs << QDir(music).filePath(QStringLiteral("Lyrics"));
            dirs << music;
        }
        if (!documents.isEmpty())
            dirs << QDir(documents).filePath(QStringLiteral("Lyrics"));

        dirs << QDir::current().filePath(QStringLiteral("lyrics"));
        dirs.removeDuplicates();
        return dirs;
    }

    QVector<NowPlayingLyricsLine> parseLrc(const QString& content)
    {
        QVector<NowPlayingLyricsLine> lines;
        const QStringList rawLines = content.split(QRegularExpression(QStringLiteral(R"(\r\n|\n|\r)")), Qt::SkipEmptyParts);
        const QRegularExpression timeTag(QStringLiteral(R"(\[(\d{1,2}):(\d{1,2})(?:\.(\d{1,3}))?\])"));

        for (const QString& rawLine : rawLines)
        {
            const auto matches = timeTag.globalMatch(rawLine);
            QList<qint64> timestamps;
            auto iterator = matches;
            int lastEnd = 0;
            while (iterator.hasNext())
            {
                const auto match = iterator.next();
                const int minutes = match.captured(1).toInt();
                const int seconds = match.captured(2).toInt();
                QString fraction = match.captured(3);
                while (fraction.size() < 3)
                    fraction += QLatin1Char('0');
                const int millis = fraction.isEmpty() ? 0 : fraction.left(3).toInt();
                timestamps.push_back(minutes * 60 * 1000LL + seconds * 1000LL + millis);
                lastEnd = match.capturedEnd();
            }

            if (timestamps.isEmpty())
                continue;

            const QString text = rawLine.mid(lastEnd).trimmed();
            for (qint64 timestamp : timestamps)
            {
                NowPlayingLyricsLine line;
                line.timestampMs = timestamp;
                line.text = text;
                lines.push_back(line);
            }
        }

        std::sort(lines.begin(), lines.end(), [](const NowPlayingLyricsLine& a, const NowPlayingLyricsLine& b)
        {
            return a.timestampMs < b.timestampMs;
        });
        return lines;
    }
}

LocalLrcLyricsProvider::LocalLrcLyricsProvider(QObject* parent)
    : INowPlayingLyricsProvider(parent)
{
}

QString LocalLrcLyricsProvider::providerId() const
{
    return QStringLiteral("local_lrc");
}

QString LocalLrcLyricsProvider::displayName() const
{
    return QStringLiteral("Local LRC Lyrics");
}

void LocalLrcLyricsProvider::requestLyrics(const NowPlayingLyricsRequest& request)
{
    const QVector<NowPlayingLyricsLine> lyrics = tryResolveLyrics(request);
    QTimer::singleShot(0, this, [this, trackKey = request.trackKey, lyrics]()
    {
        emit lyricsResolved(trackKey, lyrics);
    });
}

QVector<NowPlayingLyricsLine> LocalLrcLyricsProvider::tryResolveLyrics(const NowPlayingLyricsRequest& request) const
{
    const QStringList baseNames = candidateBaseNames(request);
    const QStringList dirs = candidateDirectories();
    for (const QString& dirPath : dirs)
    {
        QDir dir(dirPath);
        if (!dir.exists())
            continue;

        for (const QString& baseName : baseNames)
        {
            const QString path = dir.filePath(baseName + QStringLiteral(".lrc"));
            QFile file(path);
            if (!file.exists())
                continue;
            if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
                continue;

            const QByteArray raw = file.readAll();
            QString content = QString::fromUtf8(raw);
            if (content.trimmed().isEmpty())
                content = QString::fromLocal8Bit(raw);
            const QVector<NowPlayingLyricsLine> parsed = parseLrc(content);
            if (!parsed.isEmpty())
                return parsed;
        }

        const QString titleNeedle = request.title.trimmed();
        if (!titleNeedle.isEmpty())
        {
            const QFileInfoList files = dir.entryInfoList(QStringList() << QStringLiteral("*.lrc"), QDir::Files | QDir::NoSymLinks);
            for (const QFileInfo& fileInfo : files)
            {
                if (!fileInfo.fileName().contains(titleNeedle, Qt::CaseInsensitive))
                    continue;
                QFile file(fileInfo.absoluteFilePath());
                if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
                    continue;
                const QByteArray raw = file.readAll();
                QString content = QString::fromUtf8(raw);
                if (content.trimmed().isEmpty())
                    content = QString::fromLocal8Bit(raw);
                const QVector<NowPlayingLyricsLine> parsed = parseLrc(content);
                if (!parsed.isEmpty())
                    return parsed;
            }
        }
    }
    return {};
}
