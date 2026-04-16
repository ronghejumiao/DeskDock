#pragma once

#include <QWidget>

class QLabel;
class QToolButton;
class QTimer;

class NowPlayingSessionController;

class NowPlayingArtworkLabel : public QWidget
{
    Q_OBJECT

public:
    explicit NowPlayingArtworkLabel(QWidget* parent = nullptr);
    void setArtwork(const QPixmap& pixmap);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QPixmap artwork;
};

class NowPlayingSeekBar : public QWidget
{
    Q_OBJECT

public:
    explicit NowPlayingSeekBar(QWidget* parent = nullptr);
    void setValue(qint64 valueMs, qint64 durationMs);

signals:
    void seekRequested(qint64 positionMs);

protected:
    void mousePressEvent(QMouseEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    qint64 value = 0;
    qint64 duration = 0;
};

class NowPlayingWidget : public QWidget
{
    Q_OBJECT

public:
    explicit NowPlayingWidget(QWidget* parent = nullptr);
    ~NowPlayingWidget() override;

    void start();
    void stop();
    void setRenderCard(bool value);

protected:
    void paintEvent(QPaintEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;

private:
    void setArtwork(const QPixmap& pixmap);
    void updateProgressUi(qint64 positionMs, qint64 durationMs);
    void updatePlayPauseIcon(bool isPlaying);

    QString formatTime(qint64 ms) const;

    NowPlayingArtworkLabel* artworkLabel = nullptr;
    QLabel* titleLabel = nullptr;
    QLabel* artistLabel = nullptr;
    QLabel* albumLabel = nullptr;
    QLabel* timeLeftLabel = nullptr;
    QLabel* timeRightLabel = nullptr;

    NowPlayingSeekBar* seekBar = nullptr;

    QToolButton* prevButton = nullptr;
    QToolButton* playPauseButton = nullptr;
    QToolButton* nextButton = nullptr;

    QLabel* lyricLine1 = nullptr;
    QLabel* lyricLine2 = nullptr;
    QWidget* lyricsPanel = nullptr;
    QLabel* errorLabel = nullptr;

    NowPlayingSessionController* controller = nullptr;

    QColor accentColor = QColor(59, 130, 246, 24);
    bool hover = false;
    bool draggingWindow = false;
    QPoint windowDragStart;
    QPoint windowStartPos;
};
