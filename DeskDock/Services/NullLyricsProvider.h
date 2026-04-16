#pragma once

#include "Services/INowPlayingLyricsProvider.h"

class NullLyricsProvider : public INowPlayingLyricsProvider
{
    Q_OBJECT

public:
    explicit NullLyricsProvider(QObject* parent = nullptr);

    QString providerId() const override;
    QString displayName() const override;

public slots:
    void requestLyrics(const NowPlayingLyricsRequest& request) override;
};
