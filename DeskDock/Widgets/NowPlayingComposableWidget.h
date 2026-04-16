#pragma once

#include <QWidget>
#include <QHash>
#include <QJsonObject>
#include <QVector>

class QLabel;
class NowPlayingSessionController;

class NowPlayingComposableWidget : public QWidget
{
    Q_OBJECT

public:
    enum class ResizeMode
    {
        ScalePartsWithContainer = 0,
        KeepPartsSizeUntilBounds = 1,
    };

    explicit NowPlayingComposableWidget(QWidget* parent = nullptr);
    ~NowPlayingComposableWidget() override;

    void start();
    void stop();

    void setConfigurationJson(const QString& json);
    QString configurationJson() const;

    static QString defaultConfigurationJson(int designWidth, int designHeight);

    void setPartsEditingEnabled(bool value);
    bool isPartsEditingEnabled() const;
    QString ensurePart(const QString& typeId);
    void removePartByType(const QString& typeId);
    QString partIdByType(const QString& typeId) const;
    QString selectedPartId() const;
    void selectPartById(const QString& partId);
    void setSelectedPartColors(const QColor& background, const QColor& text);
    void setSelectedPartBackgroundColor(const QColor& background);
    void setSelectedPartTextColor(const QColor& text);
    QColor selectedPartBackgroundColor() const;
    QColor selectedPartTextColor() const;
    ResizeMode resizeMode() const;
    void setResizeMode(ResizeMode mode);
    QSize minimumContentSize() const;

signals:
    void configurationChanged(const QString& json);
    void selectedPartChanged(const QString& partId, const QString& typeId);
    void minimumContentSizeChanged(const QSize& size);

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    struct PartSpec
    {
        QString id;
        QString typeId;
        QRect designRect;
        QJsonObject style;
        QJsonObject config;
    };

    void rebuildParts();
    void relayoutParts();
    bool hasTransportControlsPart() const;
    void setSelectedPart(const QString& partId, const QString& typeId);
    void updateConfigurationFromLiveGeometry(const QString& partId, const QRect& actualRect);
    void emitConfigurationChanged();
    QVector<PartSpec> parsePartsFromConfig(QJsonObject& rootOut, QSize& designSizeOut) const;
    void writePartsToConfig(QJsonObject& root, const QSize& designSize, const QVector<PartSpec>& parts);
    void setPartsAndRewriteConfig(const QVector<PartSpec>& parts, const QSize& designSize);
    int indexOfPartByType(const QVector<PartSpec>& parts, const QString& typeId) const;
    int indexOfPartById(const QVector<PartSpec>& parts, const QString& partId) const;
    QSize computeMinimumContentSize(const QVector<PartSpec>& parts) const;

    NowPlayingSessionController* controller = nullptr;
    QString configJson;
    bool partsEditingEnabled = false;
    QString selectedPart;
    QString selectedPartType;
    QSize configDesignSize;
    QSize cachedMinimumContentSize;
    QVector<PartSpec> cachedParts;
    QHash<QString, QWidget*> partHostsById;

    QWidget* coverArtPart = nullptr;
    QWidget* trackMetaPart = nullptr;
    QWidget* playerSourcePart = nullptr;
    QWidget* transportControlsPart = nullptr;
    QWidget* progressPart = nullptr;
    QWidget* lyricsPart = nullptr;
    QWidget* visualizerPart = nullptr;

    QLabel* incompleteHintLabel = nullptr;
};
