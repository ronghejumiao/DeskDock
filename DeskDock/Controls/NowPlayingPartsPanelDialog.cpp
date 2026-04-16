#include "Controls/NowPlayingPartsPanelDialog.h"

#include "Widgets/NowPlayingComposableWidget.h"

#include <QFrame>
#include <QButtonGroup>
#include <QGraphicsDropShadowEffect>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSlider>
#include <QStyle>
#include <QToolButton>
#include <QVBoxLayout>
#include <QtGlobal>

namespace
{
    struct PartRowSpec
    {
        QString typeId;
        QString label;
    };

    const QVector<PartRowSpec> kParts = {
        { QStringLiteral("transport_controls"), QStringLiteral("播放控制（必选）") },
        { QStringLiteral("cover_art"), QStringLiteral("专辑封面") },
        { QStringLiteral("track_meta"), QStringLiteral("曲目信息") },
        { QStringLiteral("player_source"), QStringLiteral("当前来源播放器") },
        { QStringLiteral("progress"), QStringLiteral("进度条") },
        { QStringLiteral("lyrics"), QStringLiteral("歌词") },
        { QStringLiteral("visualizer"), QStringLiteral("可视化律动") },
    };

    QVector<QColor> defaultPalette()
    {
        return {
            QColor(255, 255, 255),
            QColor(0, 0, 0),
            QColor(15, 23, 42),
            QColor(59, 130, 246),
            QColor(34, 197, 94),
            QColor(245, 158, 11),
            QColor(239, 68, 68),
            QColor(168, 85, 247),
            QColor(14, 165, 233),
            QColor(236, 72, 153),
        };
    }

}

NowPlayingPartsPanelDialog::NowPlayingPartsPanelDialog(NowPlayingComposableWidget* targetWidget, QWidget* parent)
    : QDialog(parent)
    , target(targetWidget)
{
    setWindowTitle(QStringLiteral("正在播放：添加零件"));
    setModal(false);
    setWindowFlags((windowFlags() | Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint) & ~Qt::WindowContextHelpButtonHint);
    setAttribute(Qt::WA_TranslucentBackground, true);
    setObjectName(QStringLiteral("NowPlayingPartsPanelDialog"));

    resize(380, 520);

    card = new QFrame(this);
    card->setObjectName(QStringLiteral("card"));
    card->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);

    auto* shadow = new QGraphicsDropShadowEffect(card);
    shadow->setBlurRadius(24);
    shadow->setOffset(0, 8);
    shadow->setColor(QColor(0, 0, 0, 60));
    card->setGraphicsEffect(shadow);

    auto* content = new QVBoxLayout(card);
    content->setContentsMargins(16, 16, 16, 16);
    content->setSpacing(12);

    auto* title = new QLabel(QStringLiteral("添加零件"), card);
    title->setObjectName(QStringLiteral("title"));
    auto* subtitle = new QLabel(QStringLiteral("在桌面容器内直接拖动/缩放零件；此面板用于添加/删除与样式。"), card);
    subtitle->setObjectName(QStringLiteral("subtitle"));
    subtitle->setWordWrap(true);

    content->addWidget(title);
    content->addWidget(subtitle);

    auto* partsSection = new QFrame(card);
    partsSection->setObjectName(QStringLiteral("sectionCard"));
    auto* partsLayout = new QVBoxLayout(partsSection);
    partsLayout->setContentsMargins(12, 12, 12, 12);
    partsLayout->setSpacing(8);

    auto* partsHeader = new QLabel(QStringLiteral("可选零件"), partsSection);
    partsHeader->setObjectName(QStringLiteral("sectionTitle"));
    partsLayout->addWidget(partsHeader);

    for (const auto& p : kParts)
    {
        auto* toggle = new QToolButton(this);
        toggle->setText(p.label);
        toggle->setCheckable(true);
        toggle->setToolButtonStyle(Qt::ToolButtonTextOnly);
        toggle->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        toggle->setFixedHeight(34);
        toggle->setObjectName(QStringLiteral("partToggle"));

        toggleButtons.insert(p.typeId, toggle);
        partsLayout->addWidget(toggle);

        connect(toggle, &QToolButton::toggled, this, [this, typeId = p.typeId](bool checked)
        {
            onTogglePart(typeId, checked);
        });
    }

    content->addWidget(partsSection);

    auto* resizeSection = new QFrame(card);
    resizeSection->setObjectName(QStringLiteral("sectionCard"));
    auto* resizeLayout = new QVBoxLayout(resizeSection);
    resizeLayout->setContentsMargins(12, 12, 12, 12);
    resizeLayout->setSpacing(8);
    auto* resizeHeader = new QLabel(QStringLiteral("放缩模式"), resizeSection);
    resizeHeader->setObjectName(QStringLiteral("sectionTitle"));
    resizeLayout->addWidget(resizeHeader);

    auto* resizeButtonsRow = new QHBoxLayout();
    resizeButtonsRow->setContentsMargins(0, 0, 0, 0);
    resizeButtonsRow->setSpacing(8);
    scaleResizeButton = new QToolButton(resizeSection);
    scaleResizeButton->setObjectName(QStringLiteral("modeToggle"));
    scaleResizeButton->setText(QStringLiteral("缩放容器与零件"));
    scaleResizeButton->setCheckable(true);
    fixedResizeButton = new QToolButton(resizeSection);
    fixedResizeButton->setObjectName(QStringLiteral("modeToggle"));
    fixedResizeButton->setText(QStringLiteral("仅缩放容器"));
    fixedResizeButton->setCheckable(true);
    resizeModeGroup = new QButtonGroup(this);
    resizeModeGroup->setExclusive(true);
    resizeModeGroup->addButton(scaleResizeButton, 0);
    resizeModeGroup->addButton(fixedResizeButton, 1);
    resizeButtonsRow->addWidget(scaleResizeButton, 1);
    resizeButtonsRow->addWidget(fixedResizeButton, 1);
    resizeLayout->addLayout(resizeButtonsRow);

    auto* resizeHint = new QLabel(QStringLiteral("“仅缩放容器”会保持零件尺寸不变，容器缩小时在内容边界处停止。"), resizeSection);
    resizeHint->setObjectName(QStringLiteral("sectionHint"));
    resizeHint->setWordWrap(true);
    resizeLayout->addWidget(resizeHint);
    content->addWidget(resizeSection);

    auto* styleSection = new QFrame(card);
    styleSection->setObjectName(QStringLiteral("sectionCard"));
    auto* styleLayout = new QVBoxLayout(styleSection);
    styleLayout->setContentsMargins(12, 12, 12, 12);
    styleLayout->setSpacing(8);

    auto* styleHeader = new QLabel(QStringLiteral("样式"), styleSection);
    styleHeader->setObjectName(QStringLiteral("sectionTitle"));
    styleLayout->addWidget(styleHeader);

    selectedLabel = new QLabel(QStringLiteral("已选择：未选择"), styleSection);
    selectedLabel->setObjectName(QStringLiteral("sectionHint"));
    selectedLabel->setWordWrap(true);
    styleLayout->addWidget(selectedLabel);

    auto* styleRow = new QHBoxLayout();
    styleRow->setContentsMargins(0, 0, 0, 0);
    styleRow->setSpacing(8);
    bgSwatchButton = new QToolButton(styleSection);
    bgSwatchButton->setObjectName(QStringLiteral("swatchButton"));
    bgSwatchButton->setText(QStringLiteral("背景"));
    bgSwatchButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    bgSwatchButton->setFixedHeight(34);

    textSwatchButton = new QToolButton(styleSection);
    textSwatchButton->setObjectName(QStringLiteral("swatchButton"));
    textSwatchButton->setText(QStringLiteral("文字"));
    textSwatchButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    textSwatchButton->setFixedHeight(34);

    styleRow->addWidget(bgSwatchButton, 1);
    styleRow->addWidget(textSwatchButton, 1);
    styleLayout->addLayout(styleRow);

    inlineColorPicker = new QFrame(styleSection);
    inlineColorPicker->setObjectName(QStringLiteral("inlinePicker"));
    auto* pickerLayout = new QVBoxLayout(inlineColorPicker);
    pickerLayout->setContentsMargins(10, 10, 10, 10);
    pickerLayout->setSpacing(8);

    auto* paletteGrid = new QGridLayout();
    paletteGrid->setContentsMargins(0, 0, 0, 0);
    paletteGrid->setSpacing(6);
    const auto colors = defaultPalette();
    const int cols = 5;
    for (int i = 0; i < colors.size(); ++i)
    {
        QColor c = colors[i];
        auto* sw = new QToolButton(inlineColorPicker);
        sw->setObjectName(QStringLiteral("paletteSwatch"));
        sw->setFixedSize(28, 28);
        sw->setAutoRaise(true);
        sw->setText(QString());
        sw->setStyleSheet(QStringLiteral("QToolButton#paletteSwatch { border-radius: 8px; border: 1px solid rgba(15, 23, 42, 18); background: %1; }")
                              .arg(c.name(QColor::HexRgb)));
        paletteGrid->addWidget(sw, i / cols, i % cols);
        connect(sw, &QToolButton::clicked, this, [this, c]()
        {
            applyPickedColor(c, alphaSlider ? alphaSlider->value() : 255, inlinePickerForBackground);
        });
    }
    pickerLayout->addLayout(paletteGrid);

    auto* alphaRow = new QHBoxLayout();
    alphaRow->setContentsMargins(0, 0, 0, 0);
    alphaRow->setSpacing(8);
    auto* alphaLabel = new QLabel(QStringLiteral("透明度"), inlineColorPicker);
    alphaLabel->setObjectName(QStringLiteral("fieldLabel"));
    alphaSlider = new QSlider(Qt::Horizontal, inlineColorPicker);
    alphaSlider->setRange(0, 255);
    alphaSlider->setValue(255);
    alphaSlider->setObjectName(QStringLiteral("alphaSlider"));
    alphaRow->addWidget(alphaLabel);
    alphaRow->addWidget(alphaSlider, 1);
    pickerLayout->addLayout(alphaRow);

    inlineColorPicker->hide();
    styleLayout->addWidget(inlineColorPicker);

    content->addWidget(styleSection);

    auto* footer = new QHBoxLayout();
    footer->setContentsMargins(0, 0, 0, 0);
    footer->setSpacing(8);
    cancelButton = new QPushButton(QStringLiteral("取消"), card);
    cancelButton->setObjectName(QStringLiteral("secondaryButton"));
    saveButton = new QPushButton(QStringLiteral("保存"), card);
    saveButton->setObjectName(QStringLiteral("primaryButton"));
    footer->addStretch(1);
    footer->addWidget(cancelButton);
    footer->addWidget(saveButton);
    content->addLayout(footer);

    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(14, 14, 14, 14);
    outer->addWidget(card);
    outer->setSizeConstraint(QLayout::SetFixedSize);

    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    connect(saveButton, &QPushButton::clicked, this, &QDialog::accept);

    connect(bgSwatchButton, &QToolButton::clicked, this, [this]()
    {
        toggleInlineColorPicker(true);
    });

    connect(textSwatchButton, &QToolButton::clicked, this, [this]()
    {
        toggleInlineColorPicker(false);
    });

    connect(alphaSlider, &QSlider::valueChanged, this, [this](int value)
    {
        if (!inlineColorPicker || !inlineColorPicker->isVisible())
            return;
        applyPickedColor(inlinePickerBaseColor, value, inlinePickerForBackground);
    });

    connect(resizeModeGroup, &QButtonGroup::idClicked, this, [this](int id)
    {
        if (!this->target)
            return;
        if (id == 1)
            this->target->setResizeMode(NowPlayingComposableWidget::ResizeMode::KeepPartsSizeUntilBounds);
        else
            this->target->setResizeMode(NowPlayingComposableWidget::ResizeMode::ScalePartsWithContainer);
        syncUiFromTarget();
    });

    if (this->target)
    {
        connect(this->target, &NowPlayingComposableWidget::selectedPartChanged, this, [this](const QString&, const QString& typeId)
        {
            setSelectedTypeId(typeId);
            syncUiFromTarget();
        });
        connect(this->target, &NowPlayingComposableWidget::configurationChanged, this, [this](const QString&)
        {
            syncUiFromTarget();
        });
    }

    setStyleSheet(QStringLiteral(
        "QWidget#NowPlayingPartsPanelDialog { background: transparent; }"
        "QFrame#card {"
        "  background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 rgba(255, 255, 255, 252), stop:1 rgba(242, 247, 252, 248));"
        "  border-radius: 20px;"
        "  border: 1px solid rgba(15, 23, 42, 20);"
        "}"
        "QFrame#sectionCard {"
        "  background: rgba(255, 255, 255, 150);"
        "  border-radius: 16px;"
        "  border: 1px solid rgba(15, 23, 42, 10);"
        "}"
        "QLabel#title { font-size: 17px; font-weight: 600; color: rgba(15, 23, 42, 235); }"
        "QLabel#subtitle { font-size: 12px; color: rgba(15, 23, 42, 150); }"
        "QLabel#sectionTitle { margin-top: 0px; font-size: 13px; font-weight: 600; color: rgba(15, 23, 42, 210); }"
        "QLabel#sectionHint { font-size: 12px; color: rgba(15, 23, 42, 150); }"
        "QLabel#fieldLabel { font-size: 12px; color: rgba(15, 23, 42, 165); }"
        "QToolButton#partToggle {"
        "  border: 1px solid rgba(15, 23, 42, 14);"
        "  border-radius: 12px;"
        "  background: rgba(15, 23, 42, 6);"
        "  color: rgba(15, 23, 42, 205);"
        "  padding: 0px 12px;"
        "  text-align: left;"
        "  font-weight: 600;"
        "}"
        "QToolButton#partToggle:checked {"
        "  background: rgba(59, 130, 246, 12);"
        "  border: 1px solid rgba(59, 130, 246, 70);"
        "  color: rgba(37, 99, 235, 230);"
        "}"
        "QToolButton#swatchButton {"
        "  border: 1px solid rgba(15, 23, 42, 16);"
        "  border-radius: 12px;"
        "  background: rgba(15, 23, 42, 6);"
        "  color: rgba(15, 23, 42, 200);"
        "  padding: 0px 12px;"
        "  font-weight: 600;"
        "}"
        "QToolButton#swatchButton[active=\"true\"] {"
        "  background: rgba(59, 130, 246, 12);"
        "  border: 1px solid rgba(59, 130, 246, 110);"
        "  color: rgba(37, 99, 235, 235);"
        "}"
        "QToolButton#modeToggle {"
        "  border: 1px solid rgba(15, 23, 42, 14);"
        "  border-radius: 12px;"
        "  background: rgba(15, 23, 42, 6);"
        "  color: rgba(15, 23, 42, 205);"
        "  padding: 8px 10px;"
        "  font-weight: 600;"
        "}"
        "QToolButton#modeToggle:checked {"
        "  background: rgba(59, 130, 246, 12);"
        "  border: 1px solid rgba(59, 130, 246, 90);"
        "  color: rgba(37, 99, 235, 230);"
        "}"
        "QFrame#inlinePicker {"
        "  border: 1px solid rgba(15, 23, 42, 12);"
        "  border-radius: 14px;"
        "  background: rgba(255, 255, 255, 200);"
        "}"
        "QSlider#alphaSlider::groove:horizontal {"
        "  height: 6px;"
        "  border-radius: 3px;"
        "  background: rgba(15, 23, 42, 12);"
        "}"
        "QSlider#alphaSlider::sub-page:horizontal {"
        "  height: 6px;"
        "  border-radius: 3px;"
        "  background: rgba(59, 130, 246, 160);"
        "}"
        "QSlider#alphaSlider::add-page:horizontal {"
        "  height: 6px;"
        "  border-radius: 3px;"
        "  background: rgba(15, 23, 42, 10);"
        "}"
        "QSlider#alphaSlider::handle:horizontal {"
        "  width: 14px;"
        "  margin: -5px 0px;"
        "  border-radius: 7px;"
        "  background: rgba(255, 255, 255, 250);"
        "  border: 1px solid rgba(15, 23, 42, 28);"
        "}"
        "QPushButton#primaryButton {"
        "  background: rgba(59, 130, 246, 235);"
        "  border: 1px solid rgba(59, 130, 246, 235);"
        "  border-radius: 12px;"
        "  padding: 9px 18px;"
        "  color: rgba(255, 255, 255, 245);"
        "  font-weight: 700;"
        "}"
        "QPushButton#primaryButton:disabled {"
        "  background: rgba(59, 130, 246, 70);"
        "  border: 1px solid rgba(59, 130, 246, 70);"
        "  color: rgba(255, 255, 255, 170);"
        "}"
        "QPushButton#secondaryButton {"
        "  background: rgba(255, 255, 255, 240);"
        "  border: 1px solid rgba(15, 23, 42, 18);"
        "  border-radius: 12px;"
        "  padding: 9px 18px;"
        "  color: rgba(15, 23, 42, 210);"
        "  font-weight: 600;"
        "}"
    ));

    syncUiFromTarget();
    refreshGeometry();
}

QString NowPlayingPartsPanelDialog::typeIdToLabel(const QString& typeId) const
{
    const QString t = typeId.trimmed().toLower();
    for (const auto& p : kParts)
    {
        if (p.typeId == t)
            return p.label;
    }
    return t.isEmpty() ? QStringLiteral("未选择") : t;
}

void NowPlayingPartsPanelDialog::setSelectedTypeId(const QString& typeId)
{
    selectedTypeId = typeId.trimmed().toLower();
}

void NowPlayingPartsPanelDialog::toggleInlineColorPicker(bool forBackground)
{
    if (!target || target->selectedPartId().isEmpty())
        return;

    const bool wasVisible = inlineColorPicker && inlineColorPicker->isVisible();
    const bool previouslyForBackground = inlinePickerForBackground;
    inlinePickerForBackground = forBackground;
    if (!inlineColorPicker)
        return;
    const bool switchingTarget = previouslyForBackground != forBackground;
    const bool next = !wasVisible || switchingTarget;
    inlinePickerBaseColor = forBackground ? target->selectedPartBackgroundColor() : target->selectedPartTextColor();
    if (alphaSlider)
    {
        const QSignalBlocker blocker(alphaSlider);
        alphaSlider->setValue(inlinePickerBaseColor.alpha());
    }
    inlineColorPicker->setVisible(next);
    refreshColorButtons();
    refreshGeometry();
}

void NowPlayingPartsPanelDialog::applyPickedColor(const QColor& rgb, int alpha, bool forBackground)
{
    if (!this->target)
        return;
    if (this->target->selectedPartId().isEmpty())
        return;
    QColor c = rgb;
    c.setAlpha(qBound(0, alpha, 255));
    inlinePickerBaseColor = rgb;
    if (forBackground)
        this->target->setSelectedPartBackgroundColor(c);
    else
        this->target->setSelectedPartTextColor(c);
    syncUiFromTarget();
}

void NowPlayingPartsPanelDialog::refreshColorButtons()
{
    auto applyButtonState = [](QToolButton* button, bool active, const QColor& color)
    {
        if (!button)
            return;
        button->setProperty("active", active);
        QPixmap px(14, 14);
        px.fill(Qt::transparent);
        {
            QPainter painter(&px);
            painter.setRenderHint(QPainter::Antialiasing, true);
            painter.setPen(QPen(QColor(15, 23, 42, 30), 1));
            painter.setBrush(color);
            painter.drawRoundedRect(QRectF(0.5, 0.5, 13.0, 13.0), 4, 4);
        }
        button->setIcon(QIcon(px));
        button->setIconSize(QSize(14, 14));
        button->style()->unpolish(button);
        button->style()->polish(button);
        button->update();
    };

    const bool pickerVisible = inlineColorPicker && inlineColorPicker->isVisible();
    const QColor bg = target ? target->selectedPartBackgroundColor() : QColor(255, 255, 255, 40);
    const QColor tx = target ? target->selectedPartTextColor() : QColor(20, 20, 20, 220);
    applyButtonState(bgSwatchButton, pickerVisible && inlinePickerForBackground, bg);
    applyButtonState(textSwatchButton, pickerVisible && !inlinePickerForBackground, tx);
}

void NowPlayingPartsPanelDialog::refreshGeometry()
{
    if (layout())
        layout()->activate();
    if (card && card->layout())
        card->layout()->activate();
    const QSize hint = sizeHint().expandedTo(minimumSizeHint());
    resize(hint);
    updateGeometry();
}

void NowPlayingPartsPanelDialog::syncUiFromTarget()
{
    if (!this->target)
        return;

    for (const auto& p : kParts)
    {
        QToolButton* toggle = toggleButtons.value(p.typeId, nullptr);
        if (!toggle)
            continue;
        const bool exists = !this->target->partIdByType(p.typeId).isEmpty();
        const QSignalBlocker blocker(toggle);
        toggle->setChecked(exists);
    }

    const QString transportId = this->target->partIdByType(QStringLiteral("transport_controls"));
    saveButton->setEnabled(!transportId.isEmpty());
    if (scaleResizeButton && fixedResizeButton)
    {
        const QSignalBlocker b1(scaleResizeButton);
        const QSignalBlocker b2(fixedResizeButton);
        const bool fixed = this->target->resizeMode() == NowPlayingComposableWidget::ResizeMode::KeepPartsSizeUntilBounds;
        fixedResizeButton->setChecked(fixed);
        scaleResizeButton->setChecked(!fixed);
    }

    const QString selectedPartId = this->target->selectedPartId();
    if (selectedPartId.isEmpty())
    {
        setSelectedTypeId(QString());
        selectedLabel->setText(QStringLiteral("已选择：未选择"));
        if (bgSwatchButton)
            bgSwatchButton->setEnabled(false);
        if (textSwatchButton)
            textSwatchButton->setEnabled(false);
        if (inlineColorPicker)
            inlineColorPicker->hide();
    }
    else
    {
        if (selectedTypeId.isEmpty())
        {
            // Best-effort infer typeId from selected part id.
            for (const auto& p : kParts)
            {
                if (this->target->partIdByType(p.typeId) == selectedPartId)
                {
                    setSelectedTypeId(p.typeId);
                    break;
                }
            }
        }
        const QString sel = typeIdToLabel(selectedTypeId);
        selectedLabel->setText(QStringLiteral("已选择：%1").arg(sel));
        if (bgSwatchButton)
            bgSwatchButton->setEnabled(true);
        if (textSwatchButton)
            textSwatchButton->setEnabled(true);
    }
    refreshColorButtons();
}

void NowPlayingPartsPanelDialog::onTogglePart(const QString& typeId, bool enabled)
{
    if (!this->target)
        return;

    if (enabled)
    {
        const QString id = this->target->ensurePart(typeId);
        setSelectedTypeId(typeId);
        this->target->selectPartById(id);
    }
    else
    {
        this->target->removePartByType(typeId);
    }

    syncUiFromTarget();
}
