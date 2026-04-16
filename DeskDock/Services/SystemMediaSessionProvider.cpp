#include "Services/SystemMediaSessionProvider.h"

#include <limits>
#include <QByteArray>
#include <QDebug>
#include <QImage>
#include <QMetaObject>
#include <QStringList>
#include <QThread>
#include <QTimer>

#include <winrt/base.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Media.Control.h>
#include <winrt/Windows.Storage.Streams.h>

using namespace winrt;
using namespace winrt::Windows::Foundation;
using namespace winrt::Windows::Media::Control;
using namespace winrt::Windows::Storage::Streams;

namespace
{
    template <class Rep, class Period>
    qint64 durationToMs(std::chrono::duration<Rep, Period> d)
    {
        return static_cast<qint64>(std::chrono::duration_cast<std::chrono::milliseconds>(d).count());
    }

    QByteArray readAllBytes(IRandomAccessStreamReference const& ref)
    {
        if (!ref)
            return {};

        IRandomAccessStream stream = ref.OpenReadAsync().get();
        if (!stream)
            return {};

        const uint64_t size = stream.Size();
        if (size == 0 || size > (128ull * 1024ull * 1024ull))
            return {};

        DataReader reader(stream.GetInputStreamAt(0));
        reader.LoadAsync(static_cast<uint32_t>(size)).get();

        QByteArray bytes;
        bytes.resize(static_cast<int>(size));
        reader.ReadBytes(array_view<uint8_t>(reinterpret_cast<uint8_t*>(bytes.data()),
                                             reinterpret_cast<uint8_t*>(bytes.data()) + bytes.size()));
        return bytes;
    }

    QString toQString(const hstring& s)
    {
        return QString::fromWCharArray(s.c_str());
    }

    QString prettifyPlayerName(const QString& sourceAppId)
    {
        const QString trimmed = sourceAppId.trimmed();
        if (trimmed.isEmpty())
            return QStringLiteral("System Media Session");

        QString candidate = trimmed;
        const int bang = candidate.indexOf(QLatin1Char('!'));
        if (bang > 0)
            candidate = candidate.left(bang);
        const QStringList parts = candidate.split(QLatin1Char('.'), Qt::SkipEmptyParts);
        if (!parts.isEmpty())
            candidate = parts.constLast();
        candidate.replace(QLatin1Char('_'), QLatin1Char(' '));
        candidate.replace(QLatin1Char('-'), QLatin1Char(' '));
        if (!candidate.isEmpty())
            candidate[0] = candidate.at(0).toUpper();
        return candidate;
    }
}

struct SystemMediaSessionWorkerState
{
    NowPlayingState state;
    QByteArray artworkBytes;
};
Q_DECLARE_METATYPE(SystemMediaSessionWorkerState)

struct SystemMediaSessionProvider::Impl
{
    class Worker* worker = nullptr;
    QThread* thread = nullptr;
    bool started = false;
    NowPlayingState state;
    QString lastError;
};

class Worker : public QObject
{
    Q_OBJECT
public:
    explicit Worker(QObject* parent = nullptr)
        : QObject(parent)
    {
        tickTimer = new QTimer(this);
        tickTimer->setInterval(500);
        connect(tickTimer, &QTimer::timeout, this, &Worker::refreshPlaybackAndTimeline);
    }

    ~Worker() override
    {
        stopInternal();
    }

public slots:
    void startInternal()
    {
        if (started)
            return;
        started = true;
        try
        {
            winrt::init_apartment(winrt::apartment_type::multi_threaded);
        }
        catch (...)
        {
            started = false;
            emit workerErrorChanged(QStringLiteral("正在播放 Provider 初始化失败：WinRT 初始化失败。"));
            return;
        }

        requestManager();
        attachToCurrentSession();
        refreshAll();
        tickTimer->start();
    }

    void stopInternal()
    {
        if (!started)
            return;
        started = false;
        if (tickTimer)
            tickTimer->stop();
        detachSession();
        manager = nullptr;
    }

    void togglePlayPause()
    {
        if (!session)
            return;
        try
        {
            if (state.state.isPlaying)
                session.TryPauseAsync();
            else
                session.TryPlayAsync();
        }
        catch (...)
        {
        }
    }

    void next()
    {
        if (!session)
            return;
        try
        {
            session.TrySkipNextAsync();
        }
        catch (...)
        {
        }
    }

    void previous()
    {
        if (!session)
            return;
        try
        {
            session.TrySkipPreviousAsync();
        }
        catch (...)
        {
        }
    }

    void seekTo(qint64 positionMs)
    {
        if (!session)
            return;
        try
        {
            session.TryChangePlaybackPositionAsync(static_cast<int64_t>(positionMs));
        }
        catch (...)
        {
        }
    }

signals:
    void workerStateChanged(const SystemMediaSessionWorkerState& state);
    void workerErrorChanged(const QString& message);

private:
    void logSessionsIfNeeded(const QStringList& lines, const QString& selectedSourceId)
    {
        QString snapshot = lines.join(QLatin1Char('\n'));
        snapshot += QStringLiteral("\nselected=%1").arg(selectedSourceId);
        if (snapshot == lastSessionSnapshot)
            return;

        lastSessionSnapshot = snapshot;
        qDebug().noquote() << "[NowPlaying][SMTC] sessions:";
        for (const QString& line : lines)
            qDebug().noquote() << "  " << line;
        qDebug().noquote() << "[NowPlaying][SMTC] selected:" << selectedSourceId;
    }

    GlobalSystemMediaTransportControlsSession pickBestSession()
    {
        if (!manager)
            return nullptr;

        GlobalSystemMediaTransportControlsSession best{ nullptr };
        int bestScore = std::numeric_limits<int>::min();
        QString bestSourceId;
        QStringList sessionLines;

        try
        {
            const auto sessions = manager.GetSessions();
            const uint32_t count = sessions.Size();
            for (uint32_t index = 0; index < count; ++index)
            {
                const auto candidate = sessions.GetAt(index);
                if (!candidate)
                    continue;

                int score = 0;
                QString sourceId;
                try
                {
                    const auto info = candidate.GetPlaybackInfo();
                    const auto controls = info.Controls();
                    if (info.PlaybackStatus() == GlobalSystemMediaTransportControlsSessionPlaybackStatus::Playing)
                        score += 100;
                    if (controls.IsPlayEnabled() || controls.IsPauseEnabled())
                        score += 10;
                    if (controls.IsNextEnabled() || controls.IsPreviousEnabled())
                        score += 5;
                }
                catch (...)
                {
                }

                try
                {
                    sourceId = toQString(candidate.SourceAppUserModelId()).trimmed();
                    if (!sourceId.isEmpty())
                        score += 2;
                }
                catch (...)
                {
                }

                QString title;
                try
                {
                    const auto props = candidate.TryGetMediaPropertiesAsync().get();
                    title = toQString(props.Title()).trimmed();
                }
                catch (...)
                {
                }

                sessionLines.push_back(QStringLiteral("source=%1 | title=%2 | score=%3")
                                           .arg(sourceId.isEmpty() ? QStringLiteral("<empty>") : sourceId,
                                                title.isEmpty() ? QStringLiteral("<empty>") : title)
                                           .arg(score));

                if (!best || score > bestScore)
                {
                    best = candidate;
                    bestScore = score;
                    bestSourceId = sourceId;
                }
            }
        }
        catch (...)
        {
        }

        logSessionsIfNeeded(sessionLines, bestSourceId.isEmpty() ? QStringLiteral("<none>") : bestSourceId);

        if (best)
            return best;

        try
        {
            return manager.GetCurrentSession();
        }
        catch (...)
        {
            return nullptr;
        }
    }

    void requestManager()
    {
        if (manager)
            return;
        try
        {
            manager = GlobalSystemMediaTransportControlsSessionManager::RequestAsync().get();
        }
        catch (...)
        {
            emit workerErrorChanged(QStringLiteral("无法访问系统媒体会话。"));
        }
    }

    void attachToCurrentSession()
    {
        if (!manager)
            return;
        detachSession();
        session = pickBestSession();

        if (!session)
        {
            auto next = state;
            next.state.playerId = QStringLiteral("windows_media_session");
            next.state.playerName = QStringLiteral("System Media Session");
            next.state.sourceAppId.clear();
            next.state.title = QStringLiteral("暂无播放");
            next.state.artist.clear();
            next.state.album.clear();
            next.state.artwork = QPixmap();
            next.artworkBytes.clear();
            next.state.isAvailable = false;
            next.state.isPlaying = false;
            next.state.canPlayPause = false;
            next.state.canNext = false;
            next.state.canPrevious = false;
            next.state.canSeek = false;
            next.state.positionMs = 0;
            next.state.durationMs = 0;
            state = next;
            emit workerStateChanged(state);
        }
    }

    void detachSession()
    {
        session = nullptr;
    }

    void refreshAll()
    {
        refreshPlaybackAndTimeline();
        refreshMetadataAndArtwork();
    }

    void refreshPlaybackAndTimeline()
    {
        if (!manager)
            requestManager();
        if (manager)
        {
            auto best = pickBestSession();
            if (!session || best != session)
            {
                session = best;
                refreshMetadataAndArtwork();
            }
        }

        auto next = state;
        next.state.playerId = QStringLiteral("windows_media_session");
        next.state.playerName = QStringLiteral("System Media Session");

        if (!session)
        {
            next.state.isAvailable = false;
            next.state.canPlayPause = false;
            next.state.canNext = false;
            next.state.canPrevious = false;
            next.state.canSeek = false;
            next.state.isPlaying = false;
            next.state.positionMs = 0;
            next.state.durationMs = 0;
            state = next;
            emit workerStateChanged(state);
            return;
        }

        try
        {
            const auto info = session.GetPlaybackInfo();
            const auto controls = info.Controls();
            next.state.isAvailable = true;
            next.state.canPlayPause = controls.IsPlayEnabled() || controls.IsPauseEnabled();
            next.state.canNext = controls.IsNextEnabled();
            next.state.canPrevious = controls.IsPreviousEnabled();
            next.state.isPlaying = (info.PlaybackStatus() == GlobalSystemMediaTransportControlsSessionPlaybackStatus::Playing);

            const auto tl = session.GetTimelineProperties();
            next.state.positionMs = durationToMs(tl.Position());
            next.state.durationMs = durationToMs(tl.EndTime());
            next.state.canSeek = next.state.durationMs > 0;
        }
        catch (...)
        {
        }

        state = next;
        emit workerStateChanged(state);
    }

    void refreshMetadataAndArtwork()
    {
        auto next = state;
        next.state.playerId = QStringLiteral("windows_media_session");
        next.state.playerName = QStringLiteral("System Media Session");
        if (!session)
        {
            state = next;
            emit workerStateChanged(state);
            return;
        }

        try
        {
            auto props = session.TryGetMediaPropertiesAsync().get();
            next.state.title = toQString(props.Title());
            next.state.artist = toQString(props.Artist());
            next.state.album = toQString(props.AlbumTitle());

            const auto thumbnail = props.Thumbnail();
            if (thumbnail)
                next.artworkBytes = readAllBytes(thumbnail);

            try
            {
                next.state.sourceAppId = toQString(session.SourceAppUserModelId());
                if (!next.state.sourceAppId.trimmed().isEmpty())
                    next.state.playerName = prettifyPlayerName(next.state.sourceAppId);
            }
            catch (...)
            {
                next.state.sourceAppId.clear();
            }
        }
        catch (...)
        {
            emit workerErrorChanged(QStringLiteral("读取系统媒体信息失败。"));
        }

        state = next;
        emit workerStateChanged(state);
    }

    bool started = false;
    QTimer* tickTimer = nullptr;
    GlobalSystemMediaTransportControlsSessionManager manager{ nullptr };
    GlobalSystemMediaTransportControlsSession session{ nullptr };
    SystemMediaSessionWorkerState state;
    QString lastSessionSnapshot;
};

SystemMediaSessionProvider::SystemMediaSessionProvider(QObject* parent)
    : INowPlayingProvider(parent)
    , impl(new Impl())
{
    qRegisterMetaType<NowPlayingState>("NowPlayingState");
    qRegisterMetaType<SystemMediaSessionWorkerState>("SystemMediaSessionWorkerState");

    impl->thread = new QThread(this);
    impl->worker = new Worker();
    impl->worker->moveToThread(impl->thread);

    connect(impl->thread, &QThread::finished, impl->worker, &QObject::deleteLater);

    connect(impl->worker, &Worker::workerErrorChanged, this, [this](const QString& msg)
    {
        if (!impl)
            return;
        if (impl->lastError == msg)
            return;
        impl->lastError = msg;
        emit errorChanged(msg);
    });

    connect(impl->worker, &Worker::workerStateChanged, this, [this](const SystemMediaSessionWorkerState& workerState)
    {
        if (!impl)
            return;

        NowPlayingState next = workerState.state;
        if (!workerState.artworkBytes.isEmpty())
        {
            QImage image;
            if (image.loadFromData(workerState.artworkBytes))
                next.artwork = QPixmap::fromImage(image);
        }
        else
        {
            next.artwork = QPixmap();
        }

        impl->state = next;
        emit stateChanged(impl->state);
    });

    impl->thread->start();
}

SystemMediaSessionProvider::~SystemMediaSessionProvider()
{
    stop();
    if (impl && impl->thread)
    {
        impl->thread->quit();
        impl->thread->wait(1500);
    }
    delete impl;
    impl = nullptr;
}

QString SystemMediaSessionProvider::providerId() const
{
    return QStringLiteral("system_media_session");
}

QString SystemMediaSessionProvider::displayName() const
{
    return QStringLiteral("System Media Session");
}

void SystemMediaSessionProvider::start()
{
    if (!impl || impl->started)
        return;

    impl->started = true;
    if (impl->worker)
        QMetaObject::invokeMethod(impl->worker, "startInternal", Qt::QueuedConnection);
}

void SystemMediaSessionProvider::stop()
{
    if (!impl || !impl->started)
        return;

    impl->started = false;
    if (impl->worker)
        QMetaObject::invokeMethod(impl->worker, "stopInternal", Qt::QueuedConnection);
}

void SystemMediaSessionProvider::togglePlayPause()
{
    if (!impl || !impl->worker)
        return;
    QMetaObject::invokeMethod(impl->worker, "togglePlayPause", Qt::QueuedConnection);
}

void SystemMediaSessionProvider::next()
{
    if (!impl || !impl->worker)
        return;
    QMetaObject::invokeMethod(impl->worker, "next", Qt::QueuedConnection);
}

void SystemMediaSessionProvider::previous()
{
    if (!impl || !impl->worker)
        return;
    QMetaObject::invokeMethod(impl->worker, "previous", Qt::QueuedConnection);
}

void SystemMediaSessionProvider::seekTo(qint64 positionMs)
{
    if (!impl || !impl->worker)
        return;
    QMetaObject::invokeMethod(impl->worker, "seekTo", Qt::QueuedConnection, Q_ARG(qint64, positionMs));
}

#include "SystemMediaSessionProvider.moc"
