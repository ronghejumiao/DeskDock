#pragma once

#include "Services/NowPlayingState.h"

#include <QObject>

class INowPlayingProvider : public QObject
{
    Q_OBJECT

public:
    explicit INowPlayingProvider(QObject* parent = nullptr)
        : QObject(parent)
    {
    }

    ~INowPlayingProvider() override = default;

    virtual QString providerId() const = 0;
    virtual QString displayName() const = 0;
    virtual void start() = 0;
    virtual void stop() = 0;

public slots:
    virtual void togglePlayPause() = 0;
    virtual void next() = 0;
    virtual void previous() = 0;
    virtual void seekTo(qint64 positionMs) = 0;

signals:
    void stateChanged(const NowPlayingState& state);
    void errorChanged(const QString& message);
};
