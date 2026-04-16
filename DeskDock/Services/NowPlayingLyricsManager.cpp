#include "Services/NowPlayingLyricsManager.h"

NowPlayingLyricsManager::NowPlayingLyricsManager(QObject* parent)
    : QObject(parent)
{
    qRegisterMetaType<NowPlayingLyricsRequest>("NowPlayingLyricsRequest");
}

void NowPlayingLyricsManager::registerProvider(INowPlayingLyricsProvider* provider)
{
    if (!provider)
        return;
    if (registeredProviders.contains(provider))
        return;

    provider->setParent(this);
    registeredProviders.push_back(provider);

    connect(provider, &INowPlayingLyricsProvider::lyricsResolved, this,
        [this](const QString& trackKey, const QVector<NowPlayingLyricsLine>& lyrics)
    {
        if (lyrics.isEmpty() && lyricsCache.contains(trackKey) && !lyricsCache.value(trackKey).isEmpty())
            return;
        lyricsCache.insert(trackKey, lyrics);
        emit lyricsChanged(trackKey, lyrics);
    });
}

QVector<INowPlayingLyricsProvider*> NowPlayingLyricsManager::providers() const
{
    QVector<INowPlayingLyricsProvider*> out;
    out.reserve(registeredProviders.size());
    for (const auto& provider : registeredProviders)
    {
        if (provider)
            out.push_back(provider);
    }
    return out;
}

QString NowPlayingLyricsManager::trackKeyForState(const NowPlayingState& state) const
{
    const QString title = state.title.trimmed().toLower();
    const QString artist = state.artist.trimmed().toLower();
    const QString album = state.album.trimmed().toLower();
    if (title.isEmpty() && artist.isEmpty() && album.isEmpty())
        return QString();
    return QStringLiteral("%1|%2|%3").arg(title, artist, album);
}

QVector<NowPlayingLyricsLine> NowPlayingLyricsManager::cachedLyrics(const QString& trackKey) const
{
    return lyricsCache.value(trackKey);
}

void NowPlayingLyricsManager::requestLyricsForState(const NowPlayingState& state)
{
    const QString trackKey = trackKeyForState(state);
    if (trackKey.isEmpty())
        return;
    if (lyricsCache.contains(trackKey))
    {
        emit lyricsChanged(trackKey, lyricsCache.value(trackKey));
        return;
    }

    NowPlayingLyricsRequest request;
    request.trackKey = trackKey;
    request.title = state.title;
    request.artist = state.artist;
    request.album = state.album;
    request.sourceAppId = state.sourceAppId;

    for (const auto& provider : registeredProviders)
    {
        if (provider)
            provider->requestLyrics(request);
    }
}
