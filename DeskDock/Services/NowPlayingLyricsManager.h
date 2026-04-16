#pragma once

#include "Services/INowPlayingLyricsProvider.h"
#include "Services/NowPlayingState.h"

#include <QHash>
#include <QObject>
#include <QPointer>
#include <QVector>

class NowPlayingLyricsManager : public QObject
{
    Q_OBJECT

public:
    explicit NowPlayingLyricsManager(QObject* parent = nullptr);

    void registerProvider(INowPlayingLyricsProvider* provider);
    QVector<INowPlayingLyricsProvider*> providers() const;
    QString trackKeyForState(const NowPlayingState& state) const;
    QVector<NowPlayingLyricsLine> cachedLyrics(const QString& trackKey) const;
    void requestLyricsForState(const NowPlayingState& state);

signals:
    void lyricsChanged(const QString& trackKey, const QVector<NowPlayingLyricsLine>& lyrics);

private:
    QVector<QPointer<INowPlayingLyricsProvider>> registeredProviders;
    QHash<QString, QVector<NowPlayingLyricsLine>> lyricsCache;
};
