#pragma once

#include "Services/NowPlayingState.h"

#include <QObject>

struct NowPlayingLyricsRequest
{
    QString trackKey;
    QString title;
    QString artist;
    QString album;
    QString sourceAppId;
};

Q_DECLARE_METATYPE(NowPlayingLyricsRequest)

class INowPlayingLyricsProvider : public QObject
{
    Q_OBJECT

public:
    explicit INowPlayingLyricsProvider(QObject* parent = nullptr)
        : QObject(parent)
    {
    }

    ~INowPlayingLyricsProvider() override = default;

    virtual QString providerId() const = 0;
    virtual QString displayName() const = 0;

public slots:
    virtual void requestLyrics(const NowPlayingLyricsRequest& request) = 0;

signals:
    void lyricsResolved(const QString& trackKey, const QVector<NowPlayingLyricsLine>& lyrics);
};
