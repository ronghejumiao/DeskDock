#pragma once

#include "Services/INowPlayingProvider.h"

class QThread;

class SystemMediaSessionProvider : public INowPlayingProvider
{
    Q_OBJECT

public:
    explicit SystemMediaSessionProvider(QObject* parent = nullptr);
    ~SystemMediaSessionProvider() override;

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
    struct Impl;
    Impl* impl = nullptr;
};
