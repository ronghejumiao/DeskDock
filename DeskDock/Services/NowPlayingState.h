#pragma once

#include <QMetaType>
#include <QPixmap>
#include <QString>
#include <QVector>

struct NowPlayingLyricsLine
{
    qint64 timestampMs = 0;
    QString text;
};

struct NowPlayingState
{
    QString playerId;
    QString playerName;
    QString sourceAppId;

    bool isAvailable = false;
    bool isPlaying = false;
    bool canPlayPause = false;
    bool canNext = false;
    bool canPrevious = false;
    bool canSeek = false;

    QString title;
    QString artist;
    QString album;
    QPixmap artwork;

    qint64 positionMs = 0;
    qint64 durationMs = 0;

    QVector<NowPlayingLyricsLine> lyrics;
};

Q_DECLARE_METATYPE(NowPlayingLyricsLine)
Q_DECLARE_METATYPE(NowPlayingState)
