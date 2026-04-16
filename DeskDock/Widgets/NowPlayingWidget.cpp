#include "Widgets/NowPlayingWidget.h"

#include "Services/NowPlayingSessionController.h"

#include <QFontMetrics>
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QToolButton>
#include <QVBoxLayout>

namespace
{
    constexpr int kCorner = 18;
    constexpr int kArtworkPx = 76;
    constexpr int kButtonPx = 34;
    constexpr int kPlayPx = 40;
    constexpr int kPaddingX = 14;
    constexpr int kPaddingY = 12;

    QToolButton* makeIconButton(const QString& iconRes, int sizePx, QWidget* parent)
    {
        auto* b = new QToolButton(parent);
        b->setAutoRaise(true);
        b->setIcon(QIcon(iconRes));
        b->setIconSize(QSize(sizePx, sizePx));
        b->setFixedSize(sizePx + 10, sizePx + 10);
        b->setCursor(Qt::PointingHandCursor);
        b->setStyleSheet(
            "QToolButton {"
            "  background-color: transparent;"
            "  border: none;"
            "  border-radius: 10px;"
            "}"
            "QToolButton:hover {"
            "  background-color: rgba(255,255,255,70);"
            "}"
            "QToolButton:pressed {"
            "  background-color: rgba(0,0,0,18);"
            "}"
        );
        return b;
    }

    QColor averageColor(const QPixmap& pixmap)
    {
        if (pixmap.isNull())
            return QColor(59, 130, 246, 24);

        QImage img = pixmap.toImage().convertToFormat(QImage::Format_ARGB32_Premultiplied);
        if (img.isNull())
            return QColor(59, 130, 246, 24);

        const int stepX = qMax(1, img.width() / 28);
        const int stepY = qMax(1, img.height() / 28);

        quint64 r = 0, g = 0, b = 0;
        quint64 count = 0;

        for (int y = 0; y < img.height(); y += stepY)
        {
            const QRgb* row = reinterpret_cast<const QRgb*>(img.constScanLine(y));
            for (int x = 0; x < img.width(); x += stepX)
            {
                const QRgb px = row[x];
                const int a = qAlpha(px);
                if (a < 16)
                    continue;
                r += qRed(px);
                g += qGreen(px);
                b += qBlue(px);
                ++count;
            }
        }

        if (count == 0)
            return QColor(59, 130, 246, 24);

        QColor c(static_cast<int>(r / count), static_cast<int>(g / count), static_cast<int>(b / count));
        c.setAlpha(26);
        return c;
    }
}

NowPlayingArtworkLabel::NowPlayingArtworkLabel(QWidget* parent)
    : QWidget(parent)
{
    setFixedSize(kArtworkPx, kArtworkPx);
}

void NowPlayingArtworkLabel::setArtwork(const QPixmap& pixmap)
{
    artwork = pixmap;
    update();
}

void NowPlayingArtworkLabel::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);

    QPainterPath clip;
    clip.addRoundedRect(rect(), 14, 14);
    p.setClipPath(clip);

    if (!artwork.isNull())
    {
        const QPixmap scaled = artwork.scaled(size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
        const int x = (width() - scaled.width()) / 2;
        const int y = (height() - scaled.height()) / 2;
        p.drawPixmap(x, y, scaled);
    }
    else
    {
        p.fillRect(rect(), QColor(245, 247, 250));
        p.setPen(QColor(0, 0, 0, 35));
        p.drawLine(14, height() / 2, width() - 14, height() / 2);
    }

    p.setClipping(false);
    p.setPen(QColor(0, 0, 0, 22));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(rect().adjusted(0, 0, -1, -1), 14, 14);
}

NowPlayingSeekBar::NowPlayingSeekBar(QWidget* parent)
    : QWidget(parent)
{
    setFixedHeight(14);
    setCursor(Qt::PointingHandCursor);
}

void NowPlayingSeekBar::setValue(qint64 valueMs, qint64 durationMs)
{
    value = qMax<qint64>(0, valueMs);
    duration = qMax<qint64>(0, durationMs);
    update();
}

void NowPlayingSeekBar::mousePressEvent(QMouseEvent* event)
{
    if (duration <= 0)
        return;
    const int x = qBound(0, event->position().toPoint().x(), width());
    const double t = static_cast<double>(x) / qMax(1, width());
    emit seekRequested(static_cast<qint64>(t * static_cast<double>(duration)));
}

void NowPlayingSeekBar::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QRectF bar(0, height() / 2.0 - 3.0, width(), 6.0);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, 22));
    p.drawRoundedRect(bar, 3.0, 3.0);

    if (duration > 0)
    {
        const double t = qBound(0.0, static_cast<double>(value) / static_cast<double>(duration), 1.0);
        QRectF fill = bar;
        fill.setWidth(bar.width() * t);
        p.setBrush(QColor(59, 130, 246, 235));
        p.drawRoundedRect(fill, 3.0, 3.0);

        const qreal knobX = fill.width();
        const QPointF c(knobX, bar.center().y());
        p.setBrush(QColor(255, 255, 255, 255));
        p.setPen(QColor(0, 0, 0, 22));
        p.drawEllipse(c, 5.0, 5.0);
    }
}

NowPlayingWidget::NowPlayingWidget(QWidget* parent)
    : QWidget(parent)
    , controller(new NowPlayingSessionController(this))
{
    setAttribute(Qt::WA_StyledBackground, true);
    setAttribute(Qt::WA_Hover, true);
    setObjectName(QStringLiteral("NowPlayingWidget"));
    setStyleSheet("#NowPlayingWidget { background: transparent; }");

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(kPaddingX, kPaddingY, kPaddingX, kPaddingY);
    root->setSpacing(8);

    // Top half: left artwork + right column (title/artist/album, controls, progress bar)
    auto* topRow = new QHBoxLayout();
    topRow->setContentsMargins(0, 0, 0, 0);
    topRow->setSpacing(10);

    artworkLabel = new NowPlayingArtworkLabel(this);

    auto* infoCol = new QVBoxLayout();
    infoCol->setContentsMargins(0, 0, 0, 0);
    infoCol->setSpacing(1);

    titleLabel = new QLabel(QStringLiteral("暂无播放"), this);
    titleLabel->setStyleSheet("color: rgba(18,18,18,240); font-weight: 800; font-size: 14px;");
    titleLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    titleLabel->setMinimumHeight(16);

    artistLabel = new QLabel(QString(), this);
    artistLabel->setStyleSheet("color: rgba(18,18,18,160); font-size: 12px;");
    artistLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    artistLabel->setMinimumHeight(14);

    albumLabel = new QLabel(QString(), this);
    albumLabel->setStyleSheet("color: rgba(18,18,18,130); font-size: 12px;");
    albumLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    albumLabel->setMinimumHeight(14);

    infoCol->addWidget(titleLabel);
    infoCol->addWidget(artistLabel);
    infoCol->addWidget(albumLabel);

    auto* controls = new QHBoxLayout();
    controls->setContentsMargins(0, 4, 0, 0);
    controls->setSpacing(6);

    prevButton = makeIconButton(QStringLiteral(":/DeskDock/icons/player_prev.svg"), kButtonPx - 10, this);
    playPauseButton = makeIconButton(QStringLiteral(":/DeskDock/icons/player_play.svg"), kPlayPx - 12, this);
    nextButton = makeIconButton(QStringLiteral(":/DeskDock/icons/player_next.svg"), kButtonPx - 10, this);

    controls->addWidget(prevButton);
    controls->addWidget(playPauseButton);
    controls->addWidget(nextButton);

    infoCol->addLayout(controls);

    auto* progressRow = new QHBoxLayout();
    progressRow->setContentsMargins(0, 4, 0, 0);
    progressRow->setSpacing(8);

    timeLeftLabel = new QLabel(QStringLiteral("0:00"), this);
    timeLeftLabel->setStyleSheet("color: rgba(18,18,18,130); font-size: 11px;");
    timeRightLabel = new QLabel(QStringLiteral("0:00"), this);
    timeRightLabel->setStyleSheet("color: rgba(18,18,18,130); font-size: 11px;");
    timeLeftLabel->setFixedWidth(36);
    timeRightLabel->setFixedWidth(36);

    seekBar = new NowPlayingSeekBar(this);

    progressRow->addWidget(timeLeftLabel, 0, Qt::AlignVCenter);
    progressRow->addWidget(seekBar, 1);
    progressRow->addWidget(timeRightLabel, 0, Qt::AlignVCenter);
    infoCol->addLayout(progressRow);

    topRow->addWidget(artworkLabel, 0, Qt::AlignTop);
    topRow->addLayout(infoCol, 1);
    root->addLayout(topRow);

    auto* lyricBox = new QVBoxLayout();
    lyricsPanel = new QWidget(this);
    lyricsPanel->setAttribute(Qt::WA_StyledBackground, true);
    lyricsPanel->setStyleSheet(
        "background-color: rgba(255,255,255,18);"
        "border-top: 1px solid rgba(0,0,0,10);"
        "border-radius: 10px;"
    );

    auto* lyricPanelLayout = new QVBoxLayout(lyricsPanel);
    lyricPanelLayout->setContentsMargins(10, 8, 10, 8);
    lyricPanelLayout->setSpacing(2);

    lyricLine1 = new QLabel(QStringLiteral("♪ 这里将显示歌词（可选）"), lyricsPanel);
    lyricLine2 = new QLabel(QString(), lyricsPanel);
    lyricLine1->setStyleSheet("color: rgba(18,18,18,190); font-size: 12px; font-weight: 600;");
    lyricLine2->setStyleSheet("color: rgba(18,18,18,125); font-size: 12px;");
    lyricLine1->setWordWrap(false);
    lyricLine2->setWordWrap(false);

    lyricPanelLayout->addWidget(lyricLine1);
    lyricPanelLayout->addWidget(lyricLine2);

    lyricBox->setContentsMargins(0, 2, 0, 0);
    lyricBox->addWidget(lyricsPanel);
    root->addLayout(lyricBox);

    errorLabel = new QLabel(QString(), this);
    errorLabel->setStyleSheet("color: rgba(239,68,68,210); font-size: 11px;");
    errorLabel->setVisible(false);
    root->addWidget(errorLabel);

    connect(prevButton, &QToolButton::clicked, controller, &NowPlayingSessionController::previous);
    connect(nextButton, &QToolButton::clicked, controller, &NowPlayingSessionController::next);
    connect(playPauseButton, &QToolButton::clicked, controller, &NowPlayingSessionController::togglePlayPause);
    connect(seekBar, &NowPlayingSeekBar::seekRequested, controller, &NowPlayingSessionController::seekTo);

    connect(controller, &NowPlayingSessionController::stateChanged, this, [this](const NowPlayingSessionController::State& s)
    {
        titleLabel->setText(s.title.isEmpty() ? QStringLiteral("未知曲目") : s.title);
        artistLabel->setText(s.artist);
        albumLabel->setText(s.album);
        setArtwork(s.artwork);
        updatePlayPauseIcon(s.isPlaying);
        prevButton->setEnabled(s.canPrevious);
        nextButton->setEnabled(s.canNext);
        playPauseButton->setEnabled(s.canPlayPause);
        updateProgressUi(s.positionMs, s.durationMs);
    });
    connect(controller, &NowPlayingSessionController::errorChanged, this, [this](const QString& msg)
    {
        errorLabel->setVisible(!msg.trimmed().isEmpty());
        errorLabel->setText(msg);
    });
}

NowPlayingWidget::~NowPlayingWidget() = default;

void NowPlayingWidget::start()
{
    if (controller)
        controller->start();
}

void NowPlayingWidget::stop()
{
    if (controller)
        controller->stop();
}

void NowPlayingWidget::setArtwork(const QPixmap& pixmap)
{
    accentColor = averageColor(pixmap);
    if (artworkLabel)
        artworkLabel->setArtwork(pixmap);
    update();
}

void NowPlayingWidget::updateProgressUi(qint64 positionMs, qint64 durationMs)
{
    if (timeLeftLabel)
        timeLeftLabel->setText(formatTime(positionMs));
    if (timeRightLabel)
        timeRightLabel->setText(durationMs > 0 ? formatTime(durationMs) : QStringLiteral("0:00"));
    if (seekBar)
        seekBar->setValue(positionMs, durationMs);
}

void NowPlayingWidget::updatePlayPauseIcon(bool isPlaying)
{
    if (!playPauseButton)
        return;
    playPauseButton->setIcon(QIcon(isPlaying ? QStringLiteral(":/DeskDock/icons/player_pause.svg")
                                            : QStringLiteral(":/DeskDock/icons/player_play.svg")));
}

QString NowPlayingWidget::formatTime(qint64 ms) const
{
    const qint64 totalSec = qMax<qint64>(0, ms / 1000);
    const qint64 min = totalSec / 60;
    const qint64 sec = totalSec % 60;
    return QStringLiteral("%1:%2").arg(min).arg(sec, 2, 10, QLatin1Char('0'));
}

void NowPlayingWidget::paintEvent(QPaintEvent* event)
{
    const QVariant renderProp = property("deskdock_render_card");
    const bool renderCard = (!renderProp.isValid()) ? true : renderProp.toBool();

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QRectF r = rect().adjusted(0.5, 0.5, -0.5, -0.5);
    QPainterPath path;
    path.addRoundedRect(r, kCorner, kCorner);

    p.save();
    p.setClipPath(path);

    if (renderCard)
    {
        // Container-like translucent glass.
        const int baseAlpha = hover ? 92 : 72;
        p.fillRect(r, QColor(255, 255, 255, baseAlpha));

        // Very subtle tint from artwork so it doesn't look "flat grey".
        QColor tint = accentColor;
        tint.setAlpha(hover ? 26 : 18);
        QLinearGradient g(QPointF(0, 0), QPointF(width(), height() * 0.9));
        g.setColorAt(0.0, tint);
        QColor tint2 = tint;
        tint2.setAlpha(qMax(6, tint.alpha() / 2));
        g.setColorAt(1.0, tint2);
        p.fillRect(r, g);
    }

    p.restore();

    if (renderCard)
    {
        p.setPen(QColor(0, 0, 0, hover ? 48 : 36));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(r, kCorner, kCorner);
    }

    QWidget::paintEvent(event);
}

void NowPlayingWidget::setRenderCard(bool value)
{
    setProperty("deskdock_render_card", value);
    update();
}

void NowPlayingWidget::enterEvent(QEnterEvent* event)
{
    hover = true;
    update();
    QWidget::enterEvent(event);
}

void NowPlayingWidget::leaveEvent(QEvent* event)
{
    hover = false;
    update();
    QWidget::leaveEvent(event);
}

void NowPlayingWidget::mousePressEvent(QMouseEvent* event)
{
    // If this widget is used as a top-level preview window, allow dragging it around.
    if (event->button() == Qt::LeftButton && isWindow())
    {
        draggingWindow = true;
        windowDragStart = event->globalPosition().toPoint();
        windowStartPos = pos();
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void NowPlayingWidget::mouseMoveEvent(QMouseEvent* event)
{
    if (draggingWindow && isWindow())
    {
        const QPoint delta = event->globalPosition().toPoint() - windowDragStart;
        move(windowStartPos + delta);
        event->accept();
        return;
    }
    QWidget::mouseMoveEvent(event);
}
