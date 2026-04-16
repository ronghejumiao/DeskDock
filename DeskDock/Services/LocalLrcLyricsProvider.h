#pragma once

#include "Services/INowPlayingLyricsProvider.h"

class LocalLrcLyricsProvider : public INowPlayingLyricsProvider
{
    Q_OBJECT

public:
    explicit LocalLrcLyricsProvider(QObject* parent = nullptr);

    QString providerId() const override;
    QString displayName() const override;

public slots:
    void requestLyrics(const NowPlayingLyricsRequest& request) override;

private:
    QVector<NowPlayingLyricsLine> tryResolveLyrics(const NowPlayingLyricsRequest& request) const;
};
