#pragma once

#include "Services/NowPlayingState.h"

#include <QHash>
#include <QObject>
#include <QPointer>
#include <QVector>

class INowPlayingProvider;

class NowPlayingProviderManager : public QObject
{
    Q_OBJECT

public:
    explicit NowPlayingProviderManager(QObject* parent = nullptr);

    void registerProvider(INowPlayingProvider* provider);
    QVector<INowPlayingProvider*> providers() const;
    INowPlayingProvider* activeProvider() const;
    NowPlayingState activeState() const;

    void start();
    void stop();

public slots:
    void togglePlayPause();
    void next();
    void previous();
    void seekTo(qint64 positionMs);

signals:
    void stateChanged(const NowPlayingState& state);
    void errorChanged(const QString& message);
    void activeProviderChanged(const QString& providerId);

private:
    void refreshActiveProvider();
    void handleProviderStateChanged(INowPlayingProvider* provider, const NowPlayingState& state);

    QVector<QPointer<INowPlayingProvider>> registeredProviders;
    QHash<INowPlayingProvider*, NowPlayingState> providerStates;
    QPointer<INowPlayingProvider> currentActiveProvider;
    NowPlayingState currentState;
    bool started = false;
};
