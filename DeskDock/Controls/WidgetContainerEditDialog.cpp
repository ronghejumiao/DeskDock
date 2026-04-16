#include "Controls/WidgetContainerEditDialog.h"

#include <QComboBox>
#include <QDateTime>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QVBoxLayout>

namespace
{
    int opacityToSlider(double opacity)
    {
        const int v = qBound(20, static_cast<int>(qRound(opacity * 100.0)), 100);
        return v;
    }

    double sliderToOpacity(int v)
    {
        const int clamped = qBound(20, v, 100);
        return static_cast<double>(clamped) / 100.0;
    }
}

WidgetContainerEditDialog::WidgetContainerEditDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("编辑组件"));
    setModal(false);
    setMinimumWidth(420);
    setAttribute(Qt::WA_StyledBackground, true);

    setStyleSheet(
        "WidgetContainerEditDialog {"
        "  background-color: rgba(255,255,255,245);"
        "  border: 1px solid rgba(0,0,0,18);"
        "  border-radius: 14px;"
        "}"
        "QLabel { color: rgba(18,18,18,220); }"
        "QComboBox {"
        "  background-color: rgba(248,250,252,255);"
        "  border: 1px solid rgba(0,0,0,14);"
        "  border-radius: 10px;"
        "  padding: 6px 10px;"
        "}"
        "QComboBox:focus { border: 1px solid rgba(59,130,246,200); }"
        "QSlider::groove:horizontal { height: 6px; background: rgba(0,0,0,18); border-radius: 3px; }"
        "QSlider::sub-page:horizontal { background: rgba(59,130,246,235); border-radius: 3px; }"
        "QSlider::handle:horizontal { width: 14px; margin: -5px 0; background: rgba(255,255,255,255); border: 1px solid rgba(0,0,0,18); border-radius: 7px; }"
        "QPushButton {"
        "  height: 34px;"
        "  border-radius: 10px;"
        "  padding: 0px 16px;"
        "}"
        "QPushButton#cancelBtn {"
        "  background-color: rgba(255,255,255,255);"
        "  border: 1px solid rgba(0,0,0,14);"
        "}"
        "QPushButton#cancelBtn:hover { background-color: rgba(248,250,252,255); }"
        "QPushButton#saveBtn {"
        "  background-color: rgba(59,130,246,235);"
        "  border: 1px solid rgba(59,130,246,235);"
        "  color: rgba(255,255,255,245);"
        "  font-weight: 800;"
        "}"
        "QPushButton#saveBtn:hover { background-color: rgba(59,130,246,255); }"
    );

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(16, 14, 16, 14);
    root->setSpacing(12);

    auto* modeRow = new QHBoxLayout();
    modeRow->setSpacing(10);
    modeRow->addWidget(new QLabel(QStringLiteral("模式"), this), 0);
    modeCombo = new QComboBox(this);
    modeCombo->addItem(QStringLiteral("悬浮"), static_cast<int>(Models::ContainerMode::Hover));
    modeCombo->addItem(QStringLiteral("停靠收起"), static_cast<int>(Models::ContainerMode::Dock));
    modeRow->addWidget(modeCombo, 1);
    root->addLayout(modeRow);

    auto* dockRow = new QHBoxLayout();
    dockRow->setSpacing(10);
    dockRow->addWidget(new QLabel(QStringLiteral("停靠方向"), this), 0);
    dockSideCombo = new QComboBox(this);
    dockSideCombo->addItem(QStringLiteral("左"), static_cast<int>(Models::DockSide::Left));
    dockSideCombo->addItem(QStringLiteral("右"), static_cast<int>(Models::DockSide::Right));
    dockSideCombo->addItem(QStringLiteral("上"), static_cast<int>(Models::DockSide::Top));
    dockSideCombo->addItem(QStringLiteral("下"), static_cast<int>(Models::DockSide::Bottom));
    dockRow->addWidget(dockSideCombo, 1);
    root->addLayout(dockRow);

    auto* opacityRow = new QHBoxLayout();
    opacityRow->setSpacing(10);
    opacityRow->addWidget(new QLabel(QStringLiteral("透明度"), this), 0);
    opacitySlider = new QSlider(Qt::Horizontal, this);
    opacitySlider->setRange(20, 100);
    opacityLabel = new QLabel(QStringLiteral("100%"), this);
    opacityLabel->setMinimumWidth(48);
    opacityLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    opacityRow->addWidget(opacitySlider, 1);
    opacityRow->addWidget(opacityLabel, 0);
    root->addLayout(opacityRow);

    auto* footer = new QHBoxLayout();
    footer->addStretch(1);
    cancelButton = new QPushButton(QStringLiteral("取消"), this);
    cancelButton->setObjectName(QStringLiteral("cancelBtn"));
    saveButton = new QPushButton(QStringLiteral("保存"), this);
    saveButton->setObjectName(QStringLiteral("saveBtn"));
    footer->addWidget(cancelButton);
    footer->addWidget(saveButton);
    root->addLayout(footer);

    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    connect(saveButton, &QPushButton::clicked, this, &QDialog::accept);

    auto liveApply = [this]()
    {
        applyUiToContainer(true);
    };

    connect(modeCombo, &QComboBox::currentIndexChanged, this, [this, liveApply]()
    {
        refreshDockVisibility();
        liveApply();
    });
    connect(dockSideCombo, &QComboBox::currentIndexChanged, this, liveApply);
    connect(opacitySlider, &QSlider::valueChanged, this, [this, liveApply](int v)
    {
        opacityLabel->setText(QStringLiteral("%1%").arg(v));
        liveApply();
    });
}

void WidgetContainerEditDialog::setContainer(const Models::DockContainer& container)
{
    current = container;
    refreshUiFromContainer();
}

Models::DockContainer WidgetContainerEditDialog::container() const
{
    return current;
}

void WidgetContainerEditDialog::refreshUiFromContainer()
{
    const int mode = static_cast<int>(current.mode);
    for (int i = 0; i < modeCombo->count(); ++i)
    {
        if (modeCombo->itemData(i).toInt() == mode)
        {
            modeCombo->setCurrentIndex(i);
            break;
        }
    }

    if (current.dockSide.has_value())
    {
        const int side = static_cast<int>(*current.dockSide);
        for (int i = 0; i < dockSideCombo->count(); ++i)
        {
            if (dockSideCombo->itemData(i).toInt() == side)
            {
                dockSideCombo->setCurrentIndex(i);
                break;
            }
        }
    }
    else
    {
        dockSideCombo->setCurrentIndex(3);
    }

    const int opacityV = opacityToSlider(current.opacity);
    opacitySlider->setValue(opacityV);
    opacityLabel->setText(QStringLiteral("%1%").arg(opacityV));

    refreshDockVisibility();
}

void WidgetContainerEditDialog::applyUiToContainer(bool emitLive)
{
    const auto mode = static_cast<Models::ContainerMode>(modeCombo->currentData().toInt());
    current.mode = mode;
    if (mode == Models::ContainerMode::Dock)
        current.dockSide = static_cast<Models::DockSide>(dockSideCombo->currentData().toInt());
    else
        current.dockSide.reset();

    current.opacity = sliderToOpacity(opacitySlider->value());
    current.updatedAt = QDateTime::currentDateTimeUtc();

    if (emitLive)
        emit livePreviewChanged(current);
}

void WidgetContainerEditDialog::refreshDockVisibility()
{
    const auto mode = static_cast<Models::ContainerMode>(modeCombo->currentData().toInt());
    dockSideCombo->setEnabled(mode == Models::ContainerMode::Dock);
}
