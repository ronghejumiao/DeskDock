#pragma once

#include "Services/INowPlayingProvider.h"

class QTimer;

class NeteaseCloudMusicProvider : public INowPlayingProvider
{
    Q_OBJECT

public:
    explicit NeteaseCloudMusicProvider(QObject* parent = nullptr);
    ~NeteaseCloudMusicProvider() override;

    QString providerId() const override;
    QString displayName() const override;
    void start() override;
    void stop() override;

public slots:
    void togglePlayPause() override;
    void next() override;
    void previous() override;
    void seekTo(qint64 positionMs) override;

private:
    void refreshState();

    QTimer* timer = nullptr;
    NowPlayingState state;
    QString lastDebugSnapshot;
    bool optimisticPlayingState = true;
};
