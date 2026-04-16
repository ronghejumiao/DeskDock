#include "Widgets/NowPlayingComposableWidget.h"

#include "Services/NowPlayingSessionController.h"

#include <QApplication>
#include <QColor>
#include <QDateTime>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMouseEvent>
#include <QPalette>
#include <QPainter>
#include <QSlider>
#include <QStyle>
#include <QToolButton>
#include <QVBoxLayout>
#include <QUuid>
#include <QtGlobal>

namespace
{
    QString partTypeToString(const QString& type)
    {
        return type.trimmed().toLower();
    }

    bool partIs(const QJsonObject& p, const QString& type)
    {
        return partTypeToString(p.value(QStringLiteral("type")).toString()) == type;
    }

    QRect rectFromJson(const QJsonObject& rectObj, const QRect& fallback)
    {
        if (rectObj.isEmpty())
            return fallback;
        const int x = rectObj.value(QStringLiteral("x")).toInt(fallback.x());
        const int y = rectObj.value(QStringLiteral("y")).toInt(fallback.y());
        const int w = rectObj.value(QStringLiteral("w")).toInt(fallback.width());
        const int h = rectObj.value(QStringLiteral("h")).toInt(fallback.height());
        return QRect(x, y, w, h);
    }

    QSize designSizeFromConfig(const QJsonObject& root, const QSize& fallback)
    {
        const QJsonObject ds = root.value(QStringLiteral("designSize")).toObject();
        if (ds.isEmpty())
            return fallback;
        const int w = ds.value(QStringLiteral("w")).toInt(fallback.width());
        const int h = ds.value(QStringLiteral("h")).toInt(fallback.height());
        if (w <= 0 || h <= 0)
            return fallback;
        return QSize(w, h);
    }

    NowPlayingComposableWidget::ResizeMode resizeModeFromConfig(const QJsonObject& root)
    {
        const QString mode = root.value(QStringLiteral("resizeMode")).toString().trimmed().toLower();
        if (mode == QStringLiteral("keep_parts_size_until_bounds"))
            return NowPlayingComposableWidget::ResizeMode::KeepPartsSizeUntilBounds;
        return NowPlayingComposableWidget::ResizeMode::ScalePartsWithContainer;
    }

    QString resizeModeToConfigString(NowPlayingComposableWidget::ResizeMode mode)
    {
        if (mode == NowPlayingComposableWidget::ResizeMode::KeepPartsSizeUntilBounds)
            return QStringLiteral("keep_parts_size_until_bounds");
        return QStringLiteral("scale_parts_with_container");
    }

    QRect scaleRect(const QRect& r, const QSize& from, const QSize& to)
    {
        if (from.width() <= 0 || from.height() <= 0)
            return r;
        if (to.width() <= 0 || to.height() <= 0)
            return r;
        const double sx = double(to.width()) / double(from.width());
        const double sy = double(to.height()) / double(from.height());
        return QRect(qRound(r.x() * sx), qRound(r.y() * sy), qRound(r.width() * sx), qRound(r.height() * sy));
    }

    QWidget* makePlaceholderPart(const QString& title, QWidget* parent)
    {
        auto* w = new QWidget(parent);
        auto* l = new QVBoxLayout(w);
        l->setContentsMargins(6, 6, 6, 6);
        l->setSpacing(2);
        auto* label = new QLabel(title, w);
        label->setAlignment(Qt::AlignCenter);
        l->addWidget(label, 1);
        return w;
    }

    QWidget* makeCoverArtPart(QWidget* parent)
    {
        auto* w = new QWidget(parent);
        auto* l = new QVBoxLayout(w);
        l->setContentsMargins(0, 0, 0, 0);
        auto* label = new QLabel(w);
        label->setAlignment(Qt::AlignCenter);
        label->setScaledContents(true);
        label->setObjectName(QStringLiteral("NowPlayingCoverArtLabel"));
        l->addWidget(label, 1);
        return w;
    }

    QWidget* makeTrackMetaPart(QWidget* parent)
    {
        auto* w = new QWidget(parent);
        auto* l = new QVBoxLayout(w);
        l->setContentsMargins(6, 6, 6, 6);
        l->setSpacing(2);

        auto* title = new QLabel(QStringLiteral("—"), w);
        title->setObjectName(QStringLiteral("NowPlayingTrackTitleLabel"));
        auto* artist = new QLabel(QStringLiteral(""), w);
        artist->setObjectName(QStringLiteral("NowPlayingTrackArtistLabel"));
        auto* album = new QLabel(QStringLiteral(""), w);
        album->setObjectName(QStringLiteral("NowPlayingTrackAlbumLabel"));

        l->addWidget(title);
        l->addWidget(artist);
        l->addWidget(album);
        l->addStretch(1);
        return w;
    }

    QWidget* makePlayerSourcePart(QWidget* parent)
    {
        auto* w = new QWidget(parent);
        auto* l = new QVBoxLayout(w);
        l->setContentsMargins(6, 6, 6, 6);
        l->setSpacing(2);

        auto* caption = new QLabel(QStringLiteral("当前来源播放器"), w);
        caption->setObjectName(QStringLiteral("NowPlayingPlayerSourceCaptionLabel"));
        auto* name = new QLabel(QStringLiteral("未连接播放器"), w);
        name->setObjectName(QStringLiteral("NowPlayingPlayerSourceNameLabel"));
        auto* source = new QLabel(QStringLiteral(""), w);
        source->setObjectName(QStringLiteral("NowPlayingPlayerSourceIdLabel"));
        source->setWordWrap(true);

        l->addWidget(caption);
        l->addWidget(name);
        l->addWidget(source);
        l->addStretch(1);
        return w;
    }

    QWidget* makeLyricsPart(QWidget* parent)
    {
        auto* w = new QWidget(parent);
        auto* l = new QVBoxLayout(w);
        l->setContentsMargins(6, 6, 6, 6);
        l->setSpacing(4);

        auto* current = new QLabel(QStringLiteral("暂无歌词"), w);
        current->setObjectName(QStringLiteral("NowPlayingLyricsCurrentLabel"));
        current->setWordWrap(true);

        auto* next = new QLabel(QStringLiteral("歌词服务待接入"), w);
        next->setObjectName(QStringLiteral("NowPlayingLyricsNextLabel"));
        next->setWordWrap(true);

        l->addWidget(current);
        l->addWidget(next);
        l->addStretch(1);
        return w;
    }

    QWidget* makeTransportControlsPart(NowPlayingSessionController* controller, QWidget* parent)
    {
        auto* w = new QWidget(parent);
        auto* row = new QHBoxLayout(w);
        row->setContentsMargins(6, 6, 6, 6);
        row->setSpacing(8);

        auto* prev = new QToolButton(w);
        auto* playPause = new QToolButton(w);
        auto* next = new QToolButton(w);

        prev->setIcon(qApp->style()->standardIcon(QStyle::SP_MediaSkipBackward));
        playPause->setIcon(qApp->style()->standardIcon(QStyle::SP_MediaPlay));
        next->setIcon(qApp->style()->standardIcon(QStyle::SP_MediaSkipForward));

        row->addStretch(1);
        row->addWidget(prev);
        row->addWidget(playPause);
        row->addWidget(next);
        row->addStretch(1);

        QObject::connect(prev, &QToolButton::clicked, controller, &NowPlayingSessionController::previous);
        QObject::connect(next, &QToolButton::clicked, controller, &NowPlayingSessionController::next);
        QObject::connect(playPause, &QToolButton::clicked, controller, &NowPlayingSessionController::togglePlayPause);

        QObject::connect(controller, &NowPlayingSessionController::stateChanged, w, [prev, next, playPause](const NowPlayingSessionController::State& s)
        {
            prev->setEnabled(s.canPrevious);
            next->setEnabled(s.canNext);
            playPause->setEnabled(s.canPlayPause);
            playPause->setIcon(qApp->style()->standardIcon(s.isPlaying ? QStyle::SP_MediaPause : QStyle::SP_MediaPlay));
        });

        return w;
    }

    QWidget* makeProgressPart(NowPlayingSessionController* controller, QWidget* parent)
    {
        auto* w = new QWidget(parent);
        auto* col = new QVBoxLayout(w);
        col->setContentsMargins(6, 6, 6, 6);
        col->setSpacing(2);

        auto* slider = new QSlider(Qt::Horizontal, w);
        slider->setRange(0, 1000);
        slider->setSingleStep(5);

        QObject::connect(slider, &QSlider::sliderReleased, w, [slider, controller]()
        {
            const int v = slider->value();
            const QVariant durVar = slider->property("durationMs");
            const qint64 durationMs = durVar.isValid() ? durVar.toLongLong() : 0;
            if (durationMs <= 0)
                return;
            const qint64 pos = qRound64((double(v) / 1000.0) * double(durationMs));
            controller->seekTo(pos);
        });

        QObject::connect(controller, &NowPlayingSessionController::stateChanged, w, [slider](const NowPlayingSessionController::State& s)
        {
            slider->setEnabled(s.durationMs > 0);
            slider->setProperty("durationMs", QVariant::fromValue<qint64>(s.durationMs));
            if (s.durationMs <= 0)
            {
                slider->setValue(0);
                return;
            }
            const int v = qBound(0, int((double(s.positionMs) / double(s.durationMs)) * 1000.0), 1000);
            const QSignalBlocker blocker(slider);
            slider->setValue(v);
        });

        col->addWidget(slider);
        return w;
    }

    QColor colorFromString(const QString& s, const QColor& fallback)
    {
        QColor c(s.trimmed());
        if (!c.isValid())
            return fallback;
        return c;
    }

    void applySimplePartStyle(QWidget* w, const QJsonObject& style)
    {
        if (!w)
            return;

        const QColor bg = colorFromString(style.value(QStringLiteral("backgroundColor")).toString(), QColor(0, 0, 0, 0));
        const QColor tx = colorFromString(style.value(QStringLiteral("textColor")).toString(), QColor(20, 20, 20, 220));

        w->setAutoFillBackground(true);
        QPalette pal = w->palette();
        pal.setColor(QPalette::Window, bg);
        pal.setColor(QPalette::WindowText, tx);
        w->setPalette(pal);

        for (auto* label : w->findChildren<QLabel*>())
        {
            if (!label)
                continue;
            QPalette lp = label->palette();
            lp.setColor(QPalette::WindowText, tx);
            label->setPalette(lp);
        }
    }

    class EditablePartHost : public QWidget
    {
        Q_OBJECT
    public:
        EditablePartHost(const QString& id, const QString& typeId, QWidget* content, QWidget* parent = nullptr)
            : QWidget(parent)
            , id(id)
            , typeId(typeId)
            , content(content)
        {
            setAttribute(Qt::WA_StyledBackground, true);
            setMouseTracking(true);

            auto* l = new QVBoxLayout(this);
            l->setContentsMargins(0, 0, 0, 0);
            l->setSpacing(0);
            if (content)
            {
                content->setParent(this);
                l->addWidget(content, 1);
            }
        }

        QString partId() const { return id; }
        QString partTypeId() const { return typeId; }

        void setEditing(bool value)
        {
            editing = value;
            if (content)
                content->setEnabled(!editing);
            update();
        }

        void setSelected(bool value)
        {
            if (selected == value)
                return;
            selected = value;
            update();
        }

    signals:
        void clicked(const QString& id, const QString& typeId);
        void geometryEdited(const QString& id, const QRect& actualRect);

    protected:
        void mousePressEvent(QMouseEvent* event) override
        {
            if (!editing || event->button() != Qt::LeftButton)
            {
                QWidget::mousePressEvent(event);
                return;
            }

            emit clicked(id, typeId);

            const QPoint p = event->pos();
            const QRect brHandle(width() - 12, height() - 12, 12, 12);
            resizing = brHandle.contains(p);
            dragging = !resizing;
            dragStart = event->globalPosition().toPoint();
            startGeom = geometry();
            event->accept();
        }

        void mouseMoveEvent(QMouseEvent* event) override
        {
            if (!editing || (!dragging && !resizing) || !parentWidget())
            {
                QWidget::mouseMoveEvent(event);
                return;
            }

            const QPoint delta = event->globalPosition().toPoint() - dragStart;
            QRect next = startGeom;
            if (dragging)
                next.moveTo(startGeom.topLeft() + delta);
            else if (resizing)
                next.setSize(QSize(qMax(24, startGeom.width() + delta.x()), qMax(18, startGeom.height() + delta.y())));

            const QRect bounds = parentWidget()->rect();
            next.moveLeft(qBound(0, next.left(), qMax(0, bounds.width() - next.width())));
            next.moveTop(qBound(0, next.top(), qMax(0, bounds.height() - next.height())));
            next.setWidth(qMin(next.width(), bounds.width() - next.left()));
            next.setHeight(qMin(next.height(), bounds.height() - next.top()));

            setGeometry(next);
            emit geometryEdited(id, next);
            event->accept();
        }

        void mouseReleaseEvent(QMouseEvent* event) override
        {
            dragging = false;
            resizing = false;
            QWidget::mouseReleaseEvent(event);
        }

        void paintEvent(QPaintEvent* event) override
        {
            QWidget::paintEvent(event);
            if (!editing)
                return;

            QPainter p(this);
            p.setRenderHint(QPainter::Antialiasing, true);
            QRectF r = rect().adjusted(0, 0, -1, -1);
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(selected ? QColor(59, 130, 246) : QColor(0, 0, 0, 90), selected ? 2 : 1, selected ? Qt::SolidLine : Qt::DashLine));
            p.drawRoundedRect(r, 6, 6);

            p.setBrush(QColor(0, 0, 0, 90));
            p.setPen(Qt::NoPen);
            p.drawRect(QRect(width() - 10, height() - 10, 8, 8));
        }

    private:
        QString id;
        QString typeId;
        QWidget* content = nullptr;
        bool editing = false;
        bool selected = false;
        bool dragging = false;
        bool resizing = false;
        QPoint dragStart;
        QRect startGeom;
    };
}

NowPlayingComposableWidget::NowPlayingComposableWidget(QWidget* parent)
    : QWidget(parent)
    , controller(new NowPlayingSessionController(this))
{
    setAttribute(Qt::WA_StyledBackground, true);

    incompleteHintLabel = new QLabel(QStringLiteral("未完成：请添加“上一首/播放/下一首”零件"), this);
    incompleteHintLabel->setAlignment(Qt::AlignCenter);
    incompleteHintLabel->hide();

    connect(controller, &NowPlayingSessionController::stateChanged, this, [this](const NowPlayingSessionController::State& s)
    {
        if (coverArtPart)
        {
            auto* label = coverArtPart->findChild<QLabel*>(QStringLiteral("NowPlayingCoverArtLabel"));
            if (label)
                label->setPixmap(s.artwork);
        }
        if (trackMetaPart)
        {
            if (auto* title = trackMetaPart->findChild<QLabel*>(QStringLiteral("NowPlayingTrackTitleLabel")))
                title->setText(s.title.isEmpty() ? QStringLiteral("—") : s.title);
            if (auto* artist = trackMetaPart->findChild<QLabel*>(QStringLiteral("NowPlayingTrackArtistLabel")))
                artist->setText(s.artist);
            if (auto* album = trackMetaPart->findChild<QLabel*>(QStringLiteral("NowPlayingTrackAlbumLabel")))
                album->setText(s.album);
        }
        if (playerSourcePart)
        {
            if (auto* name = playerSourcePart->findChild<QLabel*>(QStringLiteral("NowPlayingPlayerSourceNameLabel")))
                name->setText(s.playerName.trimmed().isEmpty() ? QStringLiteral("未连接播放器") : s.playerName);
            if (auto* source = playerSourcePart->findChild<QLabel*>(QStringLiteral("NowPlayingPlayerSourceIdLabel")))
            {
                const QString sourceText = s.sourceAppId.trimmed();
                source->setText(sourceText);
                source->setVisible(!sourceText.isEmpty());
            }
        }
        if (lyricsPart)
        {
            auto* current = lyricsPart->findChild<QLabel*>(QStringLiteral("NowPlayingLyricsCurrentLabel"));
            auto* next = lyricsPart->findChild<QLabel*>(QStringLiteral("NowPlayingLyricsNextLabel"));
            if (current && next)
            {
                if (s.lyrics.isEmpty())
                {
                    current->setText(QStringLiteral("暂无歌词"));
                    next->setText(s.title.trimmed().isEmpty() ? QStringLiteral("请先开始播放") : QStringLiteral("歌词服务待接入"));
                }
                else
                {
                    int currentIndex = 0;
                    for (int i = 0; i < s.lyrics.size(); ++i)
                    {
                        if (s.lyrics[i].timestampMs <= s.positionMs)
                            currentIndex = i;
                        else
                            break;
                    }
                    current->setText(s.lyrics.value(currentIndex).text);
                    next->setText(currentIndex + 1 < s.lyrics.size() ? s.lyrics.value(currentIndex + 1).text : QString());
                }
            }
        }
    });

    setConfigurationJson(defaultConfigurationJson(width(), height()));
}

NowPlayingComposableWidget::~NowPlayingComposableWidget() = default;

void NowPlayingComposableWidget::start()
{
    if (!hasTransportControlsPart())
        return;
    controller->start();
}

void NowPlayingComposableWidget::stop()
{
    controller->stop();
}

QString NowPlayingComposableWidget::configurationJson() const
{
    return configJson;
}

QString NowPlayingComposableWidget::defaultConfigurationJson(int designWidth, int designHeight)
{
    const QDateTime nowUtc = QDateTime::currentDateTimeUtc();

    QJsonObject root;
    root.insert(QStringLiteral("version"), 1);
    root.insert(QStringLiteral("updatedAt"), nowUtc.toString(Qt::ISODateWithMs));
    root.insert(QStringLiteral("resizeMode"), QStringLiteral("scale_parts_with_container"));
    root.insert(QStringLiteral("designSize"), QJsonObject{
        { QStringLiteral("w"), qMax(1, designWidth) },
        { QStringLiteral("h"), qMax(1, designHeight) },
    });

    QJsonArray parts;
    parts.push_back(QJsonObject{
        { QStringLiteral("id"), QStringLiteral("transport") },
        { QStringLiteral("type"), QStringLiteral("transport_controls") },
        { QStringLiteral("rect"), QJsonObject{
            { QStringLiteral("x"), 16 },
            { QStringLiteral("y"), qMax(16, designHeight - 72) },
            { QStringLiteral("w"), qMax(200, qMin(320, designWidth - 32)) },
            { QStringLiteral("h"), 56 },
        }},
        { QStringLiteral("style"), QJsonObject{} },
        { QStringLiteral("config"), QJsonObject{} },
    });
    root.insert(QStringLiteral("parts"), parts);

    return QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Compact));
}

void NowPlayingComposableWidget::setConfigurationJson(const QString& json)
{
    configJson = json.trimmed();
    rebuildParts();
}

NowPlayingComposableWidget::ResizeMode NowPlayingComposableWidget::resizeMode() const
{
    QJsonObject root;
    QSize designSize;
    parsePartsFromConfig(root, designSize);
    return resizeModeFromConfig(root);
}

void NowPlayingComposableWidget::setResizeMode(ResizeMode mode)
{
    QJsonObject root;
    QSize designSize;
    auto parts = parsePartsFromConfig(root, designSize);
    const ResizeMode currentMode = resizeModeFromConfig(root);
    if (currentMode == mode)
        return;

    const QSize liveSize = size().expandedTo(QSize(1, 1));
    for (auto& part : parts)
    {
        if (QWidget* host = partHostsById.value(part.id, nullptr))
            part.designRect = host->geometry();
        else if (currentMode == ResizeMode::ScalePartsWithContainer)
            part.designRect = scaleRect(part.designRect, designSize, liveSize);
    }

    designSize = liveSize;
    root.insert(QStringLiteral("resizeMode"), resizeModeToConfigString(mode));
    writePartsToConfig(root, designSize, parts);
    configJson = QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Compact));
    rebuildParts();
    emitConfigurationChanged();
}

QSize NowPlayingComposableWidget::minimumContentSize() const
{
    return cachedMinimumContentSize;
}

void NowPlayingComposableWidget::setPartsEditingEnabled(bool value)
{
    if (partsEditingEnabled == value)
        return;
    partsEditingEnabled = value;
    for (auto it = partHostsById.begin(); it != partHostsById.end(); ++it)
    {
        auto* host = qobject_cast<EditablePartHost*>(it.value());
        if (host)
            host->setEditing(partsEditingEnabled);
    }
    if (partsEditingEnabled)
        incompleteHintLabel->hide();
    else
        incompleteHintLabel->setVisible(!hasTransportControlsPart());
    update();
}

bool NowPlayingComposableWidget::isPartsEditingEnabled() const
{
    return partsEditingEnabled;
}

QString NowPlayingComposableWidget::ensurePart(const QString& typeId)
{
    QJsonObject root;
    QSize design;
    auto parts = parsePartsFromConfig(root, design);
    const int idx = indexOfPartByType(parts, typeId);
    if (idx >= 0)
        return parts[idx].id;

    PartSpec p;
    p.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    p.typeId = typeId;
    p.style = QJsonObject{};
    p.config = QJsonObject{};

    if (design.isEmpty())
        design = size();

    const int baseX = 16;
    const int baseY = 16;
    if (typeId == QStringLiteral("transport_controls"))
        p.designRect = QRect(baseX, qMax(baseY, design.height() - 72), qMax(220, qMin(360, design.width() - 32)), 56);
    else if (typeId == QStringLiteral("cover_art"))
        p.designRect = QRect(baseX, baseY, 120, 120);
    else if (typeId == QStringLiteral("track_meta"))
        p.designRect = QRect(baseX + 132, baseY, qMax(160, design.width() - 164), 72);
    else if (typeId == QStringLiteral("player_source"))
        p.designRect = QRect(baseX + 132, baseY + 80, qMax(180, design.width() - 164), 64);
    else if (typeId == QStringLiteral("progress"))
        p.designRect = QRect(baseX, qMax(baseY, design.height() - 132), qMax(220, design.width() - 32), 40);
    else if (typeId == QStringLiteral("lyrics"))
        p.designRect = QRect(baseX, 152, qMax(220, design.width() - 32), 90);
    else if (typeId == QStringLiteral("visualizer"))
        p.designRect = QRect(baseX, 152, qMax(220, design.width() - 32), 90);
    else
        p.designRect = QRect(baseX, baseY, 200, 60);

    parts.push_back(p);
    setPartsAndRewriteConfig(parts, design);
    return p.id;
}

void NowPlayingComposableWidget::removePartByType(const QString& typeId)
{
    QJsonObject root;
    QSize design;
    auto parts = parsePartsFromConfig(root, design);
    const int idx = indexOfPartByType(parts, typeId);
    if (idx < 0)
        return;
    const QString removedId = parts[idx].id;
    parts.remove(idx);
    setPartsAndRewriteConfig(parts, design);
    if (selectedPart == removedId)
        setSelectedPart(QString(), QString());
}

QString NowPlayingComposableWidget::partIdByType(const QString& typeId) const
{
    QJsonObject root;
    QSize design;
    const auto parts = parsePartsFromConfig(root, design);
    const int idx = indexOfPartByType(parts, typeId);
    return idx >= 0 ? parts[idx].id : QString();
}

QString NowPlayingComposableWidget::selectedPartId() const
{
    return selectedPart;
}

void NowPlayingComposableWidget::selectPartById(const QString& partId)
{
    if (partId.trimmed().isEmpty())
    {
        setSelectedPart(QString(), QString());
        return;
    }
    QJsonObject root;
    QSize design;
    const auto parts = parsePartsFromConfig(root, design);
    const int idx = indexOfPartById(parts, partId);
    if (idx < 0)
        return;
    setSelectedPart(parts[idx].id, parts[idx].typeId);
}

void NowPlayingComposableWidget::setSelectedPartColors(const QColor& background, const QColor& text)
{
    if (selectedPart.trimmed().isEmpty())
        return;

    QJsonObject root;
    QSize design;
    auto parts = parsePartsFromConfig(root, design);
    const int idx = indexOfPartById(parts, selectedPart);
    if (idx < 0)
        return;

    QJsonObject style = parts[idx].style;
    style.insert(QStringLiteral("backgroundColor"), background.name(QColor::HexArgb));
    style.insert(QStringLiteral("textColor"), text.name(QColor::HexArgb));
    parts[idx].style = style;
    writePartsToConfig(root, design, parts);
    configJson = QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Compact));
    cachedParts = parts;
    if (QWidget* host = partHostsById.value(selectedPart, nullptr))
        applySimplePartStyle(host, style);
    emitConfigurationChanged();
}

void NowPlayingComposableWidget::setSelectedPartBackgroundColor(const QColor& background)
{
    if (selectedPart.trimmed().isEmpty())
        return;

    QJsonObject root;
    QSize design;
    auto parts = parsePartsFromConfig(root, design);
    const int idx = indexOfPartById(parts, selectedPart);
    if (idx < 0)
        return;
    QJsonObject style = parts[idx].style;
    style.insert(QStringLiteral("backgroundColor"), background.name(QColor::HexArgb));
    parts[idx].style = style;
    writePartsToConfig(root, design, parts);
    configJson = QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Compact));
    cachedParts = parts;
    if (QWidget* host = partHostsById.value(selectedPart, nullptr))
        applySimplePartStyle(host, style);
    emitConfigurationChanged();
}

void NowPlayingComposableWidget::setSelectedPartTextColor(const QColor& text)
{
    if (selectedPart.trimmed().isEmpty())
        return;

    QJsonObject root;
    QSize design;
    auto parts = parsePartsFromConfig(root, design);
    const int idx = indexOfPartById(parts, selectedPart);
    if (idx < 0)
        return;
    QJsonObject style = parts[idx].style;
    style.insert(QStringLiteral("textColor"), text.name(QColor::HexArgb));
    parts[idx].style = style;
    writePartsToConfig(root, design, parts);
    configJson = QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Compact));
    cachedParts = parts;
    if (QWidget* host = partHostsById.value(selectedPart, nullptr))
        applySimplePartStyle(host, style);
    emitConfigurationChanged();
}

QColor NowPlayingComposableWidget::selectedPartBackgroundColor() const
{
    if (selectedPart.trimmed().isEmpty())
        return QColor(255, 255, 255, 40);

    QJsonObject root;
    QSize design;
    const auto parts = parsePartsFromConfig(root, design);
    const int idx = indexOfPartById(parts, selectedPart);
    if (idx < 0)
        return QColor(255, 255, 255, 40);
    return colorFromString(parts[idx].style.value(QStringLiteral("backgroundColor")).toString(), QColor(255, 255, 255, 40));
}

QColor NowPlayingComposableWidget::selectedPartTextColor() const
{
    if (selectedPart.trimmed().isEmpty())
        return QColor(20, 20, 20, 220);

    QJsonObject root;
    QSize design;
    const auto parts = parsePartsFromConfig(root, design);
    const int idx = indexOfPartById(parts, selectedPart);
    if (idx < 0)
        return QColor(20, 20, 20, 220);
    return colorFromString(parts[idx].style.value(QStringLiteral("textColor")).toString(), QColor(20, 20, 20, 220));
}

bool NowPlayingComposableWidget::hasTransportControlsPart() const
{
    const auto doc = QJsonDocument::fromJson(configJson.toUtf8());
    const QJsonObject root = doc.isObject() ? doc.object() : QJsonObject();
    const QJsonArray parts = root.value(QStringLiteral("parts")).toArray();
    for (const auto& v : parts)
    {
        const QJsonObject p = v.toObject();
        if (partIs(p, QStringLiteral("transport_controls")))
            return true;
    }
    return false;
}

void NowPlayingComposableWidget::setSelectedPart(const QString& partId, const QString& typeId)
{
    selectedPart = partId;
    selectedPartType = typeId;
    for (auto it = partHostsById.begin(); it != partHostsById.end(); ++it)
    {
        auto* host = qobject_cast<EditablePartHost*>(it.value());
        if (host)
            host->setSelected(it.key() == selectedPart);
    }
    emit selectedPartChanged(selectedPart, selectedPartType);
}

void NowPlayingComposableWidget::emitConfigurationChanged()
{
    emit configurationChanged(configJson);
}

int NowPlayingComposableWidget::indexOfPartByType(const QVector<PartSpec>& parts, const QString& typeId) const
{
    const QString t = typeId.trimmed().toLower();
    for (int i = 0; i < parts.size(); ++i)
    {
        if (parts[i].typeId.trimmed().toLower() == t)
            return i;
    }
    return -1;
}

int NowPlayingComposableWidget::indexOfPartById(const QVector<PartSpec>& parts, const QString& partId) const
{
    const QString id = partId.trimmed();
    for (int i = 0; i < parts.size(); ++i)
    {
        if (parts[i].id == id)
            return i;
    }
    return -1;
}

QSize NowPlayingComposableWidget::computeMinimumContentSize(const QVector<PartSpec>& parts) const
{
    if (resizeMode() == ResizeMode::ScalePartsWithContainer)
        return QSize(0, 0);

    int maxRight = 0;
    int maxBottom = 0;
    for (const auto& part : parts)
    {
        maxRight = qMax(maxRight, part.designRect.right() + 1);
        maxBottom = qMax(maxBottom, part.designRect.bottom() + 1);
    }
    return QSize(qMax(1, maxRight), qMax(1, maxBottom));
}

QVector<NowPlayingComposableWidget::PartSpec> NowPlayingComposableWidget::parsePartsFromConfig(QJsonObject& rootOut, QSize& designSizeOut) const
{
    const auto doc = QJsonDocument::fromJson(configJson.toUtf8());
    const QJsonObject root = doc.isObject() ? doc.object() : QJsonObject();
    rootOut = root;

    designSizeOut = designSizeFromConfig(rootOut, size());
    QVector<PartSpec> parts;
    const QJsonArray arr = rootOut.value(QStringLiteral("parts")).toArray();
    parts.reserve(arr.size());
    for (const auto& v : arr)
    {
        const QJsonObject p = v.toObject();
        PartSpec ps;
        ps.id = p.value(QStringLiteral("id")).toString();
        ps.typeId = partTypeToString(p.value(QStringLiteral("type")).toString());
        ps.designRect = rectFromJson(p.value(QStringLiteral("rect")).toObject(), QRect(16, 16, 200, 60));
        ps.style = p.value(QStringLiteral("style")).toObject();
        ps.config = p.value(QStringLiteral("config")).toObject();
        if (ps.id.trimmed().isEmpty() || ps.typeId.trimmed().isEmpty())
            continue;
        parts.push_back(std::move(ps));
    }
    return parts;
}

void NowPlayingComposableWidget::writePartsToConfig(QJsonObject& root, const QSize& designSize, const QVector<PartSpec>& parts)
{
    root.insert(QStringLiteral("version"), root.value(QStringLiteral("version")).toInt(1));
    root.insert(QStringLiteral("updatedAt"), QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs));
    if (!root.contains(QStringLiteral("resizeMode")))
        root.insert(QStringLiteral("resizeMode"), QStringLiteral("scale_parts_with_container"));
    root.insert(QStringLiteral("designSize"), QJsonObject{
        { QStringLiteral("w"), qMax(1, designSize.width()) },
        { QStringLiteral("h"), qMax(1, designSize.height()) },
    });

    QJsonArray arr;
    for (const auto& p : parts)
    {
        arr.push_back(QJsonObject{
            { QStringLiteral("id"), p.id },
            { QStringLiteral("type"), p.typeId },
            { QStringLiteral("rect"), QJsonObject{
                { QStringLiteral("x"), p.designRect.x() },
                { QStringLiteral("y"), p.designRect.y() },
                { QStringLiteral("w"), p.designRect.width() },
                { QStringLiteral("h"), p.designRect.height() },
            }},
            { QStringLiteral("style"), p.style },
            { QStringLiteral("config"), p.config },
        });
    }
    root.insert(QStringLiteral("parts"), arr);
}

void NowPlayingComposableWidget::setPartsAndRewriteConfig(const QVector<PartSpec>& parts, const QSize& designSize)
{
    QJsonObject root;
    QSize ignored;
    parsePartsFromConfig(root, ignored);
    writePartsToConfig(root, designSize, parts);
    configJson = QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Compact));
    rebuildParts();
    emitConfigurationChanged();
}

void NowPlayingComposableWidget::rebuildParts()
{
    auto destroy = [](QWidget*& w)
    {
        if (!w)
            return;
        w->hide();
        w->deleteLater();
        w = nullptr;
    };

    destroy(coverArtPart);
    destroy(trackMetaPart);
    destroy(playerSourcePart);
    destroy(transportControlsPart);
    destroy(progressPart);
    destroy(lyricsPart);
    destroy(visualizerPart);

    qDeleteAll(partHostsById);
    partHostsById.clear();
    cachedParts.clear();
    configDesignSize = QSize();

    QJsonObject root;
    cachedParts = parsePartsFromConfig(root, configDesignSize);
    const QSize oldMinimumContentSize = cachedMinimumContentSize;
    cachedMinimumContentSize = computeMinimumContentSize(cachedParts);

    for (const auto& part : cachedParts)
    {
        QWidget* content = nullptr;
        if (part.typeId == QStringLiteral("cover_art"))
            content = makeCoverArtPart(this);
        else if (part.typeId == QStringLiteral("track_meta"))
            content = makeTrackMetaPart(this);
        else if (part.typeId == QStringLiteral("player_source"))
            content = makePlayerSourcePart(this);
        else if (part.typeId == QStringLiteral("transport_controls"))
            content = makeTransportControlsPart(controller, this);
        else if (part.typeId == QStringLiteral("progress"))
            content = makeProgressPart(controller, this);
        else if (part.typeId == QStringLiteral("lyrics"))
            content = makeLyricsPart(this);
        else if (part.typeId == QStringLiteral("visualizer"))
            content = makePlaceholderPart(QStringLiteral("可视化律动"), this);

        auto* host = new EditablePartHost(part.id, part.typeId, content, this);
        host->setEditing(partsEditingEnabled);
        host->setSelected(part.id == selectedPart);
        applySimplePartStyle(host, part.style);

        connect(host, &EditablePartHost::clicked, this, [this](const QString& id, const QString& typeId)
        {
            setSelectedPart(id, typeId);
        });
        connect(host, &EditablePartHost::geometryEdited, this, [this](const QString& id, const QRect& actualRect)
        {
            updateConfigurationFromLiveGeometry(id, actualRect);
        });

        partHostsById.insert(part.id, host);
        if (part.typeId == QStringLiteral("cover_art"))
            coverArtPart = host;
        else if (part.typeId == QStringLiteral("track_meta"))
            trackMetaPart = host;
        else if (part.typeId == QStringLiteral("player_source"))
            playerSourcePart = host;
        else if (part.typeId == QStringLiteral("transport_controls"))
            transportControlsPart = host;
        else if (part.typeId == QStringLiteral("progress"))
            progressPart = host;
        else if (part.typeId == QStringLiteral("lyrics"))
            lyricsPart = host;
        else if (part.typeId == QStringLiteral("visualizer"))
            visualizerPart = host;
    }

    incompleteHintLabel->setVisible(!hasTransportControlsPart() && !partsEditingEnabled);
    if (!hasTransportControlsPart())
        controller->stop();
    else
        controller->start();

    relayoutParts();
    if (cachedMinimumContentSize != oldMinimumContentSize)
        emit minimumContentSizeChanged(cachedMinimumContentSize);
}

void NowPlayingComposableWidget::updateConfigurationFromLiveGeometry(const QString& partId, const QRect& actualRect)
{
    if (!partsEditingEnabled)
        return;

    QJsonObject root;
    QSize design;
    auto parts = parsePartsFromConfig(root, design);
    if (design.isEmpty())
        design = size();
    const int idx = indexOfPartById(parts, partId);
    if (idx < 0)
        return;

    QRect dr = actualRect;
    if (resizeModeFromConfig(root) == ResizeMode::ScalePartsWithContainer)
    {
        const double sx = (design.width() > 0 && width() > 0) ? double(design.width()) / double(width()) : 1.0;
        const double sy = (design.height() > 0 && height() > 0) ? double(design.height()) / double(height()) : 1.0;
        dr = QRect(qRound(actualRect.x() * sx), qRound(actualRect.y() * sy), qRound(actualRect.width() * sx), qRound(actualRect.height() * sy));
    }
    dr.setWidth(qMax(1, dr.width()));
    dr.setHeight(qMax(1, dr.height()));
    parts[idx].designRect = dr;

    writePartsToConfig(root, design, parts);
    configJson = QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Compact));
    cachedParts = parts;
}

void NowPlayingComposableWidget::relayoutParts()
{
    QJsonObject root;
    QSize designSize;
    const auto parts = parsePartsFromConfig(root, designSize);
    const QSize actualSize = size();
    const ResizeMode mode = resizeModeFromConfig(root);

    auto place = [&](QWidget* w, const QJsonObject& p, const QRect& fallback)
    {
        if (!w)
            return;
        const QRect dr = rectFromJson(p.value(QStringLiteral("rect")).toObject(), fallback);
        const QRect ar = scaleRect(dr, designSize, actualSize);
        w->setGeometry(ar);
        w->show();
    };

    for (const auto& part : parts)
    {
        QWidget* host = partHostsById.value(part.id, nullptr);
        if (!host)
            continue;
        QRect ar = part.designRect;
        if (mode == ResizeMode::ScalePartsWithContainer)
            ar = scaleRect(part.designRect, designSize, actualSize);
        host->setGeometry(ar);
        host->show();
    }

    if (incompleteHintLabel)
        incompleteHintLabel->setGeometry(rect());
}

void NowPlayingComposableWidget::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    relayoutParts();
}

#include "NowPlayingComposableWidget.moc"
