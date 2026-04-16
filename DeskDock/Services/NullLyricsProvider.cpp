#include "Services/NullLyricsProvider.h"

#include <QTimer>

NullLyricsProvider::NullLyricsProvider(QObject* parent)
    : INowPlayingLyricsProvider(parent)
{
}

QString NullLyricsProvider::providerId() const
{
    return QStringLiteral("null_lyrics");
}

QString NullLyricsProvider::displayName() const
{
    return QStringLiteral("Null Lyrics Provider");
}

void NullLyricsProvider::requestLyrics(const NowPlayingLyricsRequest& request)
{
    QTimer::singleShot(0, this, [this, trackKey = request.trackKey]()
    {
        emit lyricsResolved(trackKey, {});
    });
}
