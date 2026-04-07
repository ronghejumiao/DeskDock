#include "Controls/SettingsWindowDialog.h"
#include <cmath>
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QSettings>
#include <QShowEvent>
#include <QVBoxLayout>

SettingsWindowDialog::SettingsWindowDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowFlags((windowFlags() | Qt::Tool) & ~Qt::WindowContextHelpButtonHint);
    setObjectName(QStringLiteral("SettingsWindowDialog"));
    setMinimumSize(520, 360);

    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(12, 12, 12, 12);
    root->setSpacing(12);

    navList = new QListWidget(this);
    navList->setFixedWidth(120);
    navList->addItem(QStringLiteral("显示"));
    navList->setCurrentRow(0);

    auto* rightPane = new QWidget(this);
    auto* rightLayout = new QVBoxLayout(rightPane);
    rightLayout->setContentsMargins(12, 12, 12, 12);
    rightLayout->setSpacing(10);

    auto* title = new QLabel(QStringLiteral("显示设置"), rightPane);
    QFont titleFont = title->font();
    titleFont.setPointSize(12);
    titleFont.setBold(true);
    title->setFont(titleFont);

    showFileNameCheck = new QCheckBox(QStringLiteral("文件显示文件名"), rightPane);
    showAppNameCheck = new QCheckBox(QStringLiteral("应用显示文件名"), rightPane);

    auto* dockTitle = new QLabel(QStringLiteral("边缘停靠"), rightPane);
    QFont dockTitleFont = dockTitle->font();
    dockTitleFont.setPointSize(12);
    dockTitleFont.setBold(true);
    dockTitle->setFont(dockTitleFont);

    auto* dockRow = new QWidget(rightPane);
    auto* dockRowLayout = new QHBoxLayout(dockRow);
    dockRowLayout->setContentsMargins(0, 0, 0, 0);
    dockRowLayout->setSpacing(8);

    auto* dockLabel = new QLabel(QStringLiteral("展开后停留时间（秒）"), dockRow);
    dockHoverStaySecondsSpin = new QDoubleSpinBox(dockRow);
    dockHoverStaySecondsSpin->setRange(0.0, 60.0);
    dockHoverStaySecondsSpin->setDecimals(2);
    dockHoverStaySecondsSpin->setSingleStep(0.5);
    dockHoverStaySecondsSpin->setKeyboardTracking(false);

    dockRowLayout->addWidget(dockLabel);
    dockRowLayout->addStretch();
    dockRowLayout->addWidget(dockHoverStaySecondsSpin);

    auto* iconRow = new QWidget(rightPane);
    auto* iconRowLayout = new QHBoxLayout(iconRow);
    iconRowLayout->setContentsMargins(0, 0, 0, 0);
    iconRowLayout->setSpacing(8);

    auto* iconLabel = new QLabel(QStringLiteral("Container 图标大小（像素）"), iconRow);
    containerIconSizeSpin = new QDoubleSpinBox(iconRow);
    containerIconSizeSpin->setRange(24.0, 64.0);
    containerIconSizeSpin->setDecimals(0);
    containerIconSizeSpin->setSingleStep(4.0);
    containerIconSizeSpin->setKeyboardTracking(false);

    iconRowLayout->addWidget(iconLabel);
    iconRowLayout->addStretch();
    iconRowLayout->addWidget(containerIconSizeSpin);

    rightLayout->addWidget(title);
    rightLayout->addWidget(showFileNameCheck);
    rightLayout->addWidget(showAppNameCheck);
    rightLayout->addSpacing(12);
    rightLayout->addWidget(dockTitle);
    rightLayout->addWidget(dockRow);
    rightLayout->addWidget(iconRow);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, rightPane);
    rightLayout->addStretch();
    rightLayout->addWidget(buttons);

    root->addWidget(navList);
    root->addWidget(rightPane, 1);

    loadSettings();

    connect(buttons, &QDialogButtonBox::accepted, this, [this]()
    {
        saveSettings();
        emit settingsChanged();
        accept();
    });
    connect(buttons, &QDialogButtonBox::rejected, this, [this]()
    {
        reject();
    });
}

void SettingsWindowDialog::showEvent(QShowEvent* event)
{
    loadSettings();
    QDialog::showEvent(event);
}

void SettingsWindowDialog::loadSettings()
{
    QSettings settings(QStringLiteral("EdgeDock"), QStringLiteral("DeskDock"));
    const bool showFileNames = settings.value(QStringLiteral("display/show_file_name"), true).toBool();
    const bool showAppNames = settings.value(QStringLiteral("display/show_app_name"), false).toBool();
    bool ok = false;
    double dockStaySeconds = settings.value(QStringLiteral("dock/hover_stay_seconds"), 2.0).toDouble(&ok);
    if (!ok)
        dockStaySeconds = 2.0;
    if (!std::isfinite(dockStaySeconds))
        dockStaySeconds = 2.0;
    dockStaySeconds = qBound(0.0, dockStaySeconds, 60.0);

    ok = false;
    double iconSize = settings.value(QStringLiteral("container/icon_size"), 48.0).toDouble(&ok);
    if (!ok)
        iconSize = 48.0;
    if (!std::isfinite(iconSize))
        iconSize = 48.0;
    iconSize = qBound(24.0, iconSize, 64.0);

    showFileNameCheck->blockSignals(true);
    showAppNameCheck->blockSignals(true);
    dockHoverStaySecondsSpin->blockSignals(true);
    containerIconSizeSpin->blockSignals(true);

    showFileNameCheck->setChecked(showFileNames);
    showAppNameCheck->setChecked(showAppNames);
    dockHoverStaySecondsSpin->setValue(dockStaySeconds);
    containerIconSizeSpin->setValue(iconSize);

    showFileNameCheck->blockSignals(false);
    showAppNameCheck->blockSignals(false);
    dockHoverStaySecondsSpin->blockSignals(false);
    containerIconSizeSpin->blockSignals(false);
}

void SettingsWindowDialog::saveSettings()
{
    QSettings settings(QStringLiteral("EdgeDock"), QStringLiteral("DeskDock"));
    settings.setValue(QStringLiteral("display/show_file_name"), showFileNameCheck->isChecked());
    settings.setValue(QStringLiteral("display/show_app_name"), showAppNameCheck->isChecked());

    double seconds = dockHoverStaySecondsSpin->value();
    if (!std::isfinite(seconds))
        seconds = 2.0;
    seconds = qBound(0.0, seconds, 60.0);
    settings.setValue(QStringLiteral("dock/hover_stay_seconds"), seconds);

    double iconSize = containerIconSizeSpin->value();
    if (!std::isfinite(iconSize))
        iconSize = 48.0;
    iconSize = qBound(24.0, iconSize, 64.0);
    settings.setValue(QStringLiteral("container/icon_size"), qRound(iconSize));
    settings.sync();
}
