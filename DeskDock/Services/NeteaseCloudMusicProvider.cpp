#include "Services/NeteaseCloudMusicProvider.h"

#include <Windows.h>
#include <Psapi.h>

#include <QDebug>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QImageReader>
#include <QRegularExpression>
#include <QTimer>

namespace
{
    struct NeteaseWindowInfo
    {
        HWND hwnd = nullptr;
        DWORD processId = 0;
        QString processName;
        QString windowTitle;
        QString className;
        QStringList childTexts;
    };

    QString windowTextFor(HWND hwnd)
    {
        const int length = GetWindowTextLengthW(hwnd);
        if (length <= 0)
            return QString();
        std::wstring buffer(length + 1, L'\0');
        const int written = GetWindowTextW(hwnd, buffer.data(), static_cast<int>(buffer.size()));
        if (written <= 0)
            return QString();
        return QString::fromWCharArray(buffer.c_str(), written);
    }

    QString processImageNameFor(DWORD processId)
    {
        QString result;
        HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ, FALSE, processId);
        if (!process)
            return result;

        wchar_t buffer[MAX_PATH];
        DWORD size = MAX_PATH;
        if (QueryFullProcessImageNameW(process, 0, buffer, &size))
            result = QFileInfo(QString::fromWCharArray(buffer, int(size))).fileName();
        else if (GetModuleBaseNameW(process, nullptr, buffer, MAX_PATH) > 0)
            result = QString::fromWCharArray(buffer);

        CloseHandle(process);
        return result;
    }

    QString classNameFor(HWND hwnd)
    {
        wchar_t buffer[256]{};
        const int written = GetClassNameW(hwnd, buffer, 256);
        if (written <= 0)
            return QString();
        return QString::fromWCharArray(buffer, written);
    }

    QStringList collectInterestingChildTexts(HWND parent)
    {
        QStringList texts;
        EnumChildWindows(parent, [](HWND hwnd, LPARAM lParam) -> BOOL
        {
            auto* out = reinterpret_cast<QStringList*>(lParam);
            if (!out)
                return FALSE;

            const QString title = windowTextFor(hwnd).trimmed();
            const QString className = classNameFor(hwnd).trimmed();
            if (!title.isEmpty())
                out->push_back(QStringLiteral("childClass=%1 | text=%2").arg(className, title));
            return TRUE;
        }, reinterpret_cast<LPARAM>(&texts));
        texts.removeDuplicates();
        return texts;
    }

    bool looksLikeNeteaseProcess(const QString& processName)
    {
        const QString lower = processName.trimmed().toLower();
        return lower == QStringLiteral("cloudmusic.exe")
            || lower == QStringLiteral("cloudmusic")
            || lower.contains(QStringLiteral("netease"));
    }

    bool looksLikeNeteaseTitle(const QString& title)
    {
        return title.contains(QString::fromUtf16(u"网易云音乐"));
    }

    QList<NeteaseWindowInfo> enumerateNeteaseWindows()
    {
        QList<NeteaseWindowInfo> windows;
        EnumWindows([](HWND hwnd, LPARAM lParam) -> BOOL
        {
            auto* out = reinterpret_cast<QList<NeteaseWindowInfo>*>(lParam);
            if (!out || !IsWindowVisible(hwnd))
                return TRUE;

            DWORD processId = 0;
            GetWindowThreadProcessId(hwnd, &processId);
            if (processId == 0)
                return TRUE;

            const QString title = windowTextFor(hwnd).trimmed();
            const QString processName = processImageNameFor(processId).trimmed();

            if (!looksLikeNeteaseProcess(processName) && !looksLikeNeteaseTitle(title))
                return TRUE;

            NeteaseWindowInfo info;
            info.hwnd = hwnd;
            info.processId = processId;
            info.processName = processName;
            info.windowTitle = title;
            info.className = classNameFor(hwnd);
            info.childTexts = collectInterestingChildTexts(hwnd);
            out->push_back(info);
            return TRUE;
        }, reinterpret_cast<LPARAM>(&windows));
        return windows;
    }

    NeteaseWindowInfo pickBestWindow(const QList<NeteaseWindowInfo>& windows)
    {
        for (const auto& window : windows)
        {
            if (!window.windowTitle.trimmed().isEmpty())
                return window;
        }
        return windows.isEmpty() ? NeteaseWindowInfo{} : windows.first();
    }

    QString cleanTitle(QString title)
    {
        title = title.trimmed();
        title.remove(QRegularExpression(QString::fromUtf16(uR"(\s*-\s*网易云音乐\s*$)")));
        title.remove(QRegularExpression(QString::fromUtf16(uR"(\s*网易云音乐\s*$)")));
        return title.trimmed();
    }

    void parseTrackMetaFromWindowTitle(const QString& windowTitle, QString& title, QString& artist)
    {
        const QString cleaned = cleanTitle(windowTitle);
        if (cleaned.isEmpty())
            return;

        const QStringList parts = cleaned.split(QStringLiteral(" - "), Qt::SkipEmptyParts);
        if (parts.size() >= 2)
        {
            title = parts[0].trimmed();
            artist = parts[1].trimmed();
            return;
        }

        title = cleaned;
    }

    void sendMediaKey(WORD virtualKey)
    {
        INPUT inputs[2]{};
        inputs[0].type = INPUT_KEYBOARD;
        inputs[0].ki.wVk = virtualKey;
        inputs[1].type = INPUT_KEYBOARD;
        inputs[1].ki.wVk = virtualKey;
        inputs[1].ki.dwFlags = KEYEVENTF_KEYUP;
        SendInput(2, inputs, sizeof(INPUT));
    }

    QStringList candidateArtworkDirectories()
    {
        QStringList dirs;
        const QString envLocalAppData = qEnvironmentVariable("LOCALAPPDATA");
        if (!envLocalAppData.isEmpty())
        {
            dirs << QDir(envLocalAppData).filePath(QStringLiteral("Netease/CloudMusic/Cache"));
            dirs << QDir(envLocalAppData).filePath(QStringLiteral("Netease/CloudMusic/Cache/Image"));
            dirs << QDir(envLocalAppData).filePath(QStringLiteral("Netease/CloudMusic/Cache/Picture"));
            dirs << QDir(envLocalAppData).filePath(QStringLiteral("NetEase/CloudMusic/Cache"));
            dirs << QDir(envLocalAppData).filePath(QStringLiteral("NetEase/CloudMusic/Cache/Image"));
            dirs << QDir(envLocalAppData).filePath(QStringLiteral("NetEase/CloudMusic/Cache/Picture"));
        }
        dirs.removeDuplicates();
        return dirs;
    }

    QPixmap tryFindArtworkByTitle(const QString& title)
    {
        const QString needle = title.trimmed();
        if (needle.isEmpty())
            return {};

        const QStringList filters = { QStringLiteral("*.jpg"), QStringLiteral("*.jpeg"), QStringLiteral("*.png"), QStringLiteral("*.webp") };
        for (const QString& dirPath : candidateArtworkDirectories())
        {
            QDir dir(dirPath);
            if (!dir.exists())
                continue;

            QDirIterator it(dirPath, filters, QDir::Files, QDirIterator::Subdirectories);
            int scanned = 0;
            while (it.hasNext() && scanned < 400)
            {
                const QString filePath = it.next();
                ++scanned;
                const QFileInfo info(filePath);
                if (!info.fileName().contains(needle, Qt::CaseInsensitive))
                    continue;

                QImageReader reader(filePath);
                const QImage image = reader.read();
                if (!image.isNull())
                    return QPixmap::fromImage(image);
            }
        }
        return {};
    }
}

NeteaseCloudMusicProvider::NeteaseCloudMusicProvider(QObject* parent)
    : INowPlayingProvider(parent)
{
    timer = new QTimer(this);
    timer->setInterval(1000);
    connect(timer, &QTimer::timeout, this, &NeteaseCloudMusicProvider::refreshState);
}

NeteaseCloudMusicProvider::~NeteaseCloudMusicProvider() = default;

QString NeteaseCloudMusicProvider::providerId() const
{
    return QStringLiteral("netease_cloud_music");
}

QString NeteaseCloudMusicProvider::displayName() const
{
    return QString::fromUtf16(u"网易云音乐");
}

void NeteaseCloudMusicProvider::start()
{
    refreshState();
    if (timer)
        timer->start();
}

void NeteaseCloudMusicProvider::stop()
{
    if (timer)
        timer->stop();
}

void NeteaseCloudMusicProvider::togglePlayPause()
{
    sendMediaKey(VK_MEDIA_PLAY_PAUSE);
}

void NeteaseCloudMusicProvider::next()
{
    sendMediaKey(VK_MEDIA_NEXT_TRACK);
}

void NeteaseCloudMusicProvider::previous()
{
    sendMediaKey(VK_MEDIA_PREV_TRACK);
}

void NeteaseCloudMusicProvider::seekTo(qint64)
{
}

void NeteaseCloudMusicProvider::refreshState()
{
    const QList<NeteaseWindowInfo> windows = enumerateNeteaseWindows();
    const NeteaseWindowInfo best = pickBestWindow(windows);

    QStringList debugLines;
    for (const auto& window : windows)
    {
        debugLines.push_back(QStringLiteral("process=%1 | class=%2 | title=%3")
                                 .arg(window.processName.isEmpty() ? QStringLiteral("<empty>") : window.processName,
                                      window.className.isEmpty() ? QStringLiteral("<empty>") : window.className,
                                      window.windowTitle.isEmpty() ? QStringLiteral("<empty>") : window.windowTitle));
        for (const QString& child : window.childTexts)
            debugLines.push_back(QStringLiteral("  %1").arg(child));
    }
    const QString snapshot = debugLines.join(QLatin1Char('\n'));
    if (snapshot != lastDebugSnapshot)
    {
        lastDebugSnapshot = snapshot;
        qDebug().noquote() << "[NowPlaying][Netease] windows:";
        if (debugLines.isEmpty())
            qDebug().noquote() << "   <none>";
        for (const QString& line : debugLines)
            qDebug().noquote() << "  " << line;
    }

    NowPlayingState next;
    next.playerId = providerId();
    next.playerName = displayName();
    next.sourceAppId = best.processName;
    next.isAvailable = !windows.isEmpty();
    next.canPlayPause = next.isAvailable;
    next.canNext = next.isAvailable;
    next.canPrevious = next.isAvailable;
    next.canSeek = false;
    next.isPlaying = state.isPlaying;

    parseTrackMetaFromWindowTitle(best.windowTitle, next.title, next.artist);
    if (next.title.isEmpty() && next.artist.isEmpty())
    {
        next.isPlaying = false;
    }
    else if (state.title != next.title || state.artist != next.artist)
    {
        next.isPlaying = true;
        next.artwork = tryFindArtworkByTitle(next.title);
    }
    else
    {
        next.artwork = state.artwork;
    }

    if (state.playerId != next.playerId
        || state.playerName != next.playerName
        || state.sourceAppId != next.sourceAppId
        || state.isAvailable != next.isAvailable
        || state.isPlaying != next.isPlaying
        || state.title != next.title
        || state.artist != next.artist
        || state.artwork.cacheKey() != next.artwork.cacheKey()
        || state.canPlayPause != next.canPlayPause
        || state.canNext != next.canNext
        || state.canPrevious != next.canPrevious)
    {
        state = next;
        emit stateChanged(state);
    }
}
