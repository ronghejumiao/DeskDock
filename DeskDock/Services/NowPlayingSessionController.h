#pragma once

#include "Services/NowPlayingState.h"

#include <QObject>

class NowPlayingSessionController : public QObject
{
    Q_OBJECT

public:
    using State = NowPlayingState;

    explicit NowPlayingSessionController(QObject* parent = nullptr);
    ~NowPlayingSessionController() override;

    void start();
    void stop();

public slots:
    void togglePlayPause();
    void next();
    void previous();
    void seekTo(qint64 positionMs);

signals:
    void stateChanged(const NowPlayingSessionController::State& state);
    void errorChanged(const QString& message);

private:
    struct Impl;
    Impl* impl = nullptr;
};
