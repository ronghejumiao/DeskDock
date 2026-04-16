#include "Services/NowPlayingSessionController.h"

#include "Services/NowPlayingLyricsManager.h"
#include "Services/LocalLrcLyricsProvider.h"
#include "Services/NeteaseCloudMusicProvider.h"
#include "Services/NowPlayingProviderManager.h"
#include "Services/NullLyricsProvider.h"
#include "Services/SystemMediaSessionProvider.h"

struct NowPlayingSessionController::Impl
{
    NowPlayingProviderManager* providerManager = nullptr;
    NowPlayingLyricsManager* lyricsManager = nullptr;
    bool started = false;
    State state;
    QString lastError;
    QString currentTrackKey;
};

NowPlayingSessionController::NowPlayingSessionController(QObject* parent)
    : QObject(parent)
    , impl(new Impl())
{
    qRegisterMetaType<NowPlayingState>("NowPlayingState");
    qRegisterMetaType<NowPlayingSessionController::State>("NowPlayingSessionController::State");

    impl->providerManager = new NowPlayingProviderManager(this);
    impl->providerManager->registerProvider(new NeteaseCloudMusicProvider(impl->providerManager));
    impl->providerManager->registerProvider(new SystemMediaSessionProvider(impl->providerManager));
    impl->lyricsManager = new NowPlayingLyricsManager(this);
    impl->lyricsManager->registerProvider(new LocalLrcLyricsProvider(impl->lyricsManager));
    impl->lyricsManager->registerProvider(new NullLyricsProvider(impl->lyricsManager));

    connect(impl->providerManager, &NowPlayingProviderManager::stateChanged, this, [this](const NowPlayingState& state)
    {
        if (!impl)
            return;
        const QString nextTrackKey = impl->lyricsManager ? impl->lyricsManager->trackKeyForState(state) : QString();
        impl->state = state;
        impl->state.lyrics = impl->lyricsManager ? impl->lyricsManager->cachedLyrics(nextTrackKey) : QVector<NowPlayingLyricsLine>{};
        impl->currentTrackKey = nextTrackKey;
        emit stateChanged(impl->state);
        if (impl->lyricsManager && !nextTrackKey.isEmpty())
            impl->lyricsManager->requestLyricsForState(state);
    });

    connect(impl->lyricsManager, &NowPlayingLyricsManager::lyricsChanged, this,
        [this](const QString& trackKey, const QVector<NowPlayingLyricsLine>& lyrics)
    {
        if (!impl || trackKey != impl->currentTrackKey)
            return;
        impl->state.lyrics = lyrics;
        emit stateChanged(impl->state);
    });

    connect(impl->providerManager, &NowPlayingProviderManager::errorChanged, this, [this](const QString& message)
    {
        if (!impl)
            return;
        if (impl->lastError == message)
            return;
        impl->lastError = message;
        emit errorChanged(message);
    });
}

NowPlayingSessionController::~NowPlayingSessionController()
{
    stop();
    delete impl;
    impl = nullptr;
}

void NowPlayingSessionController::start()
{
    if (!impl || impl->started || !impl->providerManager)
        return;
    impl->started = true;
    impl->providerManager->start();
}

void NowPlayingSessionController::stop()
{
    if (!impl || !impl->started || !impl->providerManager)
        return;
    impl->started = false;
    impl->providerManager->stop();
}

void NowPlayingSessionController::togglePlayPause()
{
    if (!impl || !impl->providerManager)
        return;
    impl->providerManager->togglePlayPause();
}

void NowPlayingSessionController::next()
{
    if (!impl || !impl->providerManager)
        return;
    impl->providerManager->next();
}

void NowPlayingSessionController::previous()
{
    if (!impl || !impl->providerManager)
        return;
    impl->providerManager->previous();
}

void NowPlayingSessionController::seekTo(qint64 positionMs)
{
    if (!impl || !impl->providerManager)
        return;
    impl->providerManager->seekTo(positionMs);
}
