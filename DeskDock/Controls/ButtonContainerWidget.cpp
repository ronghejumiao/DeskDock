#include "Controls/ButtonContainerWidget.h"
#include <QPushButton>
#include <QIcon>
#include <QHBoxLayout>
#include <QGraphicsOpacityEffect>
#include <QParallelAnimationGroup>
#include <QPropertyAnimation>
#include <QResizeEvent>
#include <QImage>
#include <QPainter>
#include <QSvgRenderer>

namespace
{
    QRect alphaBounds(const QImage& image)
    {
        int minX = image.width();
        int minY = image.height();
        int maxX = -1;
        int maxY = -1;

        for (int y = 0; y < image.height(); ++y)
        {
            const QRgb* row = reinterpret_cast<const QRgb*>(image.constScanLine(y));
            for (int x = 0; x < image.width(); ++x)
            {
                if (qAlpha(row[x]) > 8)
                {
                    if (x < minX)
                        minX = x;
                    if (y < minY)
                        minY = y;
                    if (x > maxX)
                        maxX = x;
                    if (y > maxY)
                        maxY = y;
                }
            }
        }

        if (maxX < minX || maxY < minY)
            return QRect();

        return QRect(QPoint(minX, minY), QPoint(maxX, maxY));
    }

    QImage tintImage(const QImage& source, const QColor& color)
    {
        if (source.isNull())
            return source;

        QImage result = source.convertToFormat(QImage::Format_ARGB32);
        for (int y = 0; y < result.height(); ++y)
        {
            QRgb* row = reinterpret_cast<QRgb*>(result.scanLine(y));
            for (int x = 0; x < result.width(); ++x)
            {
                const int a = qAlpha(row[x]);
                if (a <= 0)
                    continue;
                row[x] = qRgba(color.red(), color.green(), color.blue(), a);
            }
        }
        return result;
    }

    QIcon makeNormalizedTintedIcon(const QString& resourcePath, const QColor& color, int targetPx)
    {
        const int renderPx = qMax(128, targetPx * 8);
        QSvgRenderer renderer(resourcePath);
        if (!renderer.isValid())
            return QIcon(resourcePath);

        QImage renderedImg(QSize(renderPx, renderPx), QImage::Format_ARGB32);
        renderedImg.fill(Qt::transparent);
        {
            QPainter p(&renderedImg);
            p.setRenderHint(QPainter::Antialiasing, true);
            p.setRenderHint(QPainter::SmoothPixmapTransform, true);
            renderer.render(&p, QRectF(0, 0, renderPx, renderPx));
        }

        const QRect bounds = alphaBounds(renderedImg);
        if (bounds.isNull())
            return QIcon(resourcePath);

        const QImage cropped = renderedImg.copy(bounds);
        const QImage tinted = tintImage(cropped, color);
        const QImage scaled = tinted.scaled(QSize(targetPx, targetPx), Qt::KeepAspectRatio, Qt::SmoothTransformation);

        QImage finalImg(QSize(targetPx, targetPx), QImage::Format_ARGB32);
        finalImg.fill(Qt::transparent);
        {
            QPainter p(&finalImg);
            p.setRenderHint(QPainter::Antialiasing, true);
            p.setRenderHint(QPainter::SmoothPixmapTransform, true);
            const int x = (finalImg.width() - scaled.width()) / 2;
            const int y = (finalImg.height() - scaled.height()) / 2;
            p.drawImage(x, y, scaled);
        }

        return QIcon(QPixmap::fromImage(finalImg));
    }
}

ButtonContainerWidget::ButtonContainerWidget(QWidget* parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("ButtonContainerWidget"));

    const QColor iconColor(70, 70, 70, 230);

    const QSize containerSize(
        (paddingPx * 2) + (buttonSizePx * 3) + (spacingPx * 2),
        (paddingPx * 2) + buttonSizePx);
    setFixedSize(containerSize);

    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet(
        "#ButtonContainerWidget { background-color: rgba(255,255,255,32); border-radius: 12px; }"
        "#ButtonContainerWidget:hover { background-color: rgba(255,255,255,64); }");

    QString buttonStyle = QStringLiteral(
        "QPushButton {"
        "  background-color: transparent;"
        "  border: none;"
        "  padding: 0px;"
        "  border-radius: 8px;"
        "}"
        "QPushButton:hover {"
        "  background-color: rgba(255,255,255,64);"
        "}"
        "QPushButton:checked {"
        "  background-color: rgba(0,0,0,24);"
        "}"
    );

    normalPanel = new QWidget(this);
    editPanel = new QWidget(this);

    auto* normalLayout = new QHBoxLayout(normalPanel);
    normalLayout->setContentsMargins(0, 0, 0, 0);
    normalLayout->setSpacing(spacingPx);

    editButton = new QPushButton(normalPanel);
    settingsButton = new QPushButton(normalPanel);
    exitButton = new QPushButton(normalPanel);

    editButton->setIcon(makeNormalizedTintedIcon(QStringLiteral(":/DeskDock/icons/edit.svg"), iconColor, iconSizePx));
    settingsButton->setIcon(makeNormalizedTintedIcon(QStringLiteral(":/DeskDock/icons/settings.svg"), iconColor, iconSizePx));
    exitButton->setIcon(makeNormalizedTintedIcon(QStringLiteral(":/DeskDock/icons/exit.svg"), iconColor, iconSizePx));

    editButton->setIconSize(QSize(iconSizePx, iconSizePx));
    settingsButton->setIconSize(QSize(iconSizePx, iconSizePx));
    exitButton->setIconSize(QSize(iconSizePx, iconSizePx));

    editButton->setFixedSize(buttonSizePx, buttonSizePx);
    settingsButton->setFixedSize(buttonSizePx, buttonSizePx);
    exitButton->setFixedSize(buttonSizePx, buttonSizePx);

    editButton->setStyleSheet(buttonStyle);
    settingsButton->setStyleSheet(buttonStyle);
    exitButton->setStyleSheet(buttonStyle);

    normalLayout->addWidget(editButton);
    normalLayout->addWidget(settingsButton);
    normalLayout->addWidget(exitButton);

    auto* editLayout = new QHBoxLayout(editPanel);
    editLayout->setContentsMargins(0, 0, 0, 0);
    editLayout->setSpacing(spacingPx);

    addContainerButton = new QPushButton(editPanel);
    editContainerButton = new QPushButton(editPanel);
    backButton = new QPushButton(editPanel);

    addContainerButton->setCheckable(true);
    editContainerButton->setCheckable(true);

    addContainerButton->setIcon(makeNormalizedTintedIcon(QStringLiteral(":/DeskDock/icons/addContainer.svg"), iconColor, iconSizePx));
    editContainerButton->setIcon(makeNormalizedTintedIcon(QStringLiteral(":/DeskDock/icons/editContainer.svg"), iconColor, iconSizePx));
    backButton->setIcon(makeNormalizedTintedIcon(QStringLiteral(":/DeskDock/icons/back.svg"), iconColor, iconSizePx));

    addContainerButton->setIconSize(QSize(iconSizePx, iconSizePx));
    editContainerButton->setIconSize(QSize(iconSizePx, iconSizePx));
    backButton->setIconSize(QSize(iconSizePx, iconSizePx));

    addContainerButton->setFixedSize(buttonSizePx, buttonSizePx);
    editContainerButton->setFixedSize(buttonSizePx, buttonSizePx);
    backButton->setFixedSize(buttonSizePx, buttonSizePx);

    addContainerButton->setStyleSheet(buttonStyle);
    editContainerButton->setStyleSheet(buttonStyle);
    backButton->setStyleSheet(buttonStyle);

    editLayout->addWidget(addContainerButton);
    editLayout->addWidget(editContainerButton);
    editLayout->addWidget(backButton);

    normalOpacity = new QGraphicsOpacityEffect(normalPanel);
    normalOpacity->setOpacity(1.0);
    normalPanel->setGraphicsEffect(normalOpacity);

    editOpacity = new QGraphicsOpacityEffect(editPanel);
    editOpacity->setOpacity(1.0);
    editPanel->setGraphicsEffect(editOpacity);

    normalPanel->show();
    editPanel->hide();

    layoutPanels();

    connect(editButton, &QPushButton::clicked, this, [this]()
    {
        if (animating || editMode)
            return;
        applyMode(true, true);
        emit editModeChanged(true);
    });
    connect(backButton, &QPushButton::clicked, this, [this]()
    {
        if (animating || !editMode)
            return;
        applyMode(false, true);
        emit editModeChanged(false);
    });

    connect(addContainerButton, &QPushButton::toggled, this, [this](bool checked)
    {
        if (checked && editContainerButton)
            editContainerButton->setChecked(false);
        emit addContainerToggled(checked);
        if (checked)
            emit addContainerClicked();
    });
    connect(editContainerButton, &QPushButton::toggled, this, [this](bool checked)
    {
        if (checked && addContainerButton)
            addContainerButton->setChecked(false);
        emit editContainerToggled(checked);
        if (checked)
            emit editContainerClicked();
    });
    connect(settingsButton, &QPushButton::clicked, this, &ButtonContainerWidget::settingsClicked);
    connect(exitButton, &QPushButton::clicked, this, &ButtonContainerWidget::exitClicked);
}

bool ButtonContainerWidget::isEditMode() const
{
    return editMode;
}

void ButtonContainerWidget::setEditMode(bool value, bool animated)
{
    if (editMode == value)
        return;
    applyMode(value, animated);
}

void ButtonContainerWidget::resizeEvent(QResizeEvent* event)
{
    layoutPanels();
    QWidget::resizeEvent(event);
}

void ButtonContainerWidget::layoutPanels()
{
    const QSize panelSize((buttonSizePx * 3) + (spacingPx * 2), buttonSizePx);
    const QPoint basePos(
        (width() - panelSize.width()) / 2,
        (height() - panelSize.height()) / 2);

    normalPanel->setFixedSize(panelSize);
    editPanel->setFixedSize(panelSize);

    if (!animating)
    {
        normalPanel->move(basePos);
        editPanel->move(basePos);
    }
}

void ButtonContainerWidget::applyMode(bool value, bool animated)
{
    if (animating)
        return;

    editMode = value;

    constexpr int animationOffset = 10;
    constexpr int durationMs = 170;
    const QSize panelSize((buttonSizePx * 3) + (spacingPx * 2), buttonSizePx);
    const QPoint basePos(
        (width() - panelSize.width()) / 2,
        (height() - panelSize.height()) / 2);

    auto setAllEnabled = [this](bool enabled)
    {
        if (editButton)
            editButton->setEnabled(enabled);
        if (settingsButton)
            settingsButton->setEnabled(enabled);
        if (exitButton)
            exitButton->setEnabled(enabled);
        if (addContainerButton)
            addContainerButton->setEnabled(enabled);
        if (editContainerButton)
            editContainerButton->setEnabled(enabled);
        if (backButton)
            backButton->setEnabled(enabled);
    };

    QWidget* outgoing = value ? normalPanel : editPanel;
    QWidget* incoming = value ? editPanel : normalPanel;
    QGraphicsOpacityEffect* outgoingOpacity = value ? normalOpacity : editOpacity;
    QGraphicsOpacityEffect* incomingOpacity = value ? editOpacity : normalOpacity;

    if (!animated)
    {
        outgoing->hide();
        incoming->show();
        outgoing->move(basePos);
        incoming->move(basePos);
        outgoingOpacity->setOpacity(1.0);
        incomingOpacity->setOpacity(1.0);
        if (!editMode)
        {
            if (addContainerButton)
                addContainerButton->setChecked(false);
            if (editContainerButton)
                editContainerButton->setChecked(false);
        }
        return;
    }

    animating = true;
    setAllEnabled(false);

    layoutPanels();

    incoming->show();
    incoming->raise();

    outgoing->move(basePos);
    incoming->move(basePos + QPoint(0, animationOffset));

    outgoingOpacity->setOpacity(1.0);
    incomingOpacity->setOpacity(0.0);

    auto* group = new QParallelAnimationGroup(this);

    auto* outPos = new QPropertyAnimation(outgoing, "pos", group);
    outPos->setDuration(durationMs);
    outPos->setStartValue(basePos);
    outPos->setEndValue(basePos + QPoint(0, -animationOffset));
    outPos->setEasingCurve(QEasingCurve::OutCubic);

    auto* inPos = new QPropertyAnimation(incoming, "pos", group);
    inPos->setDuration(durationMs);
    inPos->setStartValue(basePos + QPoint(0, animationOffset));
    inPos->setEndValue(basePos);
    inPos->setEasingCurve(QEasingCurve::OutBack);

    auto* outOpacityAnim = new QPropertyAnimation(outgoingOpacity, "opacity", group);
    outOpacityAnim->setDuration(durationMs);
    outOpacityAnim->setStartValue(1.0);
    outOpacityAnim->setEndValue(0.0);
    outOpacityAnim->setEasingCurve(QEasingCurve::OutCubic);

    auto* inOpacityAnim = new QPropertyAnimation(incomingOpacity, "opacity", group);
    inOpacityAnim->setDuration(durationMs);
    inOpacityAnim->setStartValue(0.0);
    inOpacityAnim->setEndValue(1.0);
    inOpacityAnim->setEasingCurve(QEasingCurve::OutCubic);

    connect(group, &QParallelAnimationGroup::finished, this, [this, outgoing, incoming, basePos, setAllEnabled]()
    {
        outgoing->hide();
        outgoing->move(basePos);
        incoming->move(basePos);
        if (!editMode)
        {
            if (addContainerButton)
                addContainerButton->setChecked(false);
            if (editContainerButton)
                editContainerButton->setChecked(false);
        }
        if (normalOpacity)
            normalOpacity->setOpacity(1.0);
        if (editOpacity)
            editOpacity->setOpacity(1.0);
        animating = false;
        setAllEnabled(true);
    });

    group->start(QAbstractAnimation::DeleteWhenStopped);
}
