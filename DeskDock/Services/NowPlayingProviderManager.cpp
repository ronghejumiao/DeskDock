#include "Services/NowPlayingProviderManager.h"

#include "Services/INowPlayingProvider.h"

#include <limits>

namespace
{
    int scoreState(const NowPlayingState& state)
    {
        int score = 0;
        if (state.isAvailable)
            score += 10;
        if (state.isPlaying)
            score += 100;
        if (!state.title.trimmed().isEmpty())
            score += 5;
        if (state.canPlayPause)
            score += 2;
        if (state.playerId == QStringLiteral("netease_cloud_music"))
            score += 20;
        return score;
    }
}

NowPlayingProviderManager::NowPlayingProviderManager(QObject* parent)
    : QObject(parent)
{
    qRegisterMetaType<NowPlayingState>("NowPlayingState");
}

void NowPlayingProviderManager::registerProvider(INowPlayingProvider* provider)
{
    if (!provider)
        return;
    if (registeredProviders.contains(provider))
        return;

    provider->setParent(this);
    registeredProviders.push_back(provider);

    connect(provider, &INowPlayingProvider::stateChanged, this, [this, provider](const NowPlayingState& state)
    {
        handleProviderStateChanged(provider, state);
    });

    connect(provider, &INowPlayingProvider::errorChanged, this, [this, provider](const QString& message)
    {
        if (currentActiveProvider == provider || !currentActiveProvider)
            emit errorChanged(message);
    });

    connect(provider, &QObject::destroyed, this, [this, provider]()
    {
        registeredProviders.removeAll(provider);
        providerStates.remove(provider);
        if (currentActiveProvider == provider)
        {
            currentActiveProvider = nullptr;
            currentState = NowPlayingState{};
            refreshActiveProvider();
        }
    });

    if (started)
        provider->start();
}

QVector<INowPlayingProvider*> NowPlayingProviderManager::providers() const
{
    QVector<INowPlayingProvider*> out;
    out.reserve(registeredProviders.size());
    for (const auto& provider : registeredProviders)
    {
        if (provider)
            out.push_back(provider);
    }
    return out;
}

INowPlayingProvider* NowPlayingProviderManager::activeProvider() const
{
    return currentActiveProvider;
}

NowPlayingState NowPlayingProviderManager::activeState() const
{
    return currentState;
}

void NowPlayingProviderManager::start()
{
    if (started)
        return;
    started = true;
    for (const auto& provider : registeredProviders)
    {
        if (provider)
            provider->start();
    }
}

void NowPlayingProviderManager::stop()
{
    if (!started)
        return;
    started = false;
    for (const auto& provider : registeredProviders)
    {
        if (provider)
            provider->stop();
    }
}

void NowPlayingProviderManager::togglePlayPause()
{
    if (currentActiveProvider)
        currentActiveProvider->togglePlayPause();
}

void NowPlayingProviderManager::next()
{
    if (currentActiveProvider)
        currentActiveProvider->next();
}

void NowPlayingProviderManager::previous()
{
    if (currentActiveProvider)
        currentActiveProvider->previous();
}

void NowPlayingProviderManager::seekTo(qint64 positionMs)
{
    if (currentActiveProvider)
        currentActiveProvider->seekTo(positionMs);
}

void NowPlayingProviderManager::refreshActiveProvider()
{
    INowPlayingProvider* bestProvider = nullptr;
    NowPlayingState bestState;
    int bestScore = std::numeric_limits<int>::min();

    for (const auto& provider : registeredProviders)
    {
        if (!provider)
            continue;
        const NowPlayingState state = providerStates.value(provider, NowPlayingState{});
        const int score = scoreState(state);
        if (!bestProvider || score > bestScore)
        {
            bestProvider = provider;
            bestState = state;
            bestScore = score;
        }
    }

    const QString previousProviderId = currentActiveProvider ? currentActiveProvider->providerId() : QString();
    currentActiveProvider = bestProvider;
    currentState = bestState;

    const QString nextProviderId = currentActiveProvider ? currentActiveProvider->providerId() : QString();
    if (previousProviderId != nextProviderId)
        emit activeProviderChanged(nextProviderId);

    emit stateChanged(currentState);
}

void NowPlayingProviderManager::handleProviderStateChanged(INowPlayingProvider* provider, const NowPlayingState& state)
{
    if (!provider)
        return;
    providerStates.insert(provider, state);
    refreshActiveProvider();
}
