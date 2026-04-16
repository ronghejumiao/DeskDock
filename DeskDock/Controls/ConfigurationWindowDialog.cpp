#include "Controls/ConfigurationWindowDialog.h"
#include "Controls/FileDropLineEdit.h"
#include "Models/LaunchCandidate.h"
#include "Services/AppDiscoveryService.h"
#include "Services/UserLaunchItemImportService.h"
#include "Utils/IconDecodeHelper.h"

#include <QComboBox>
#include <QDateTime>
#include <QDir>
#include <QEvent>
#include <QFileDialog>
#include <QFileIconProvider>
#include <QFileInfo>
#include <QCryptographicHash>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QGuiApplication>
#include <QLabel>
#include <QListWidget>
#include <QLineEdit>
#include <QMenu>
#include <QPainter>
#include <QProgressBar>
#include <QScreen>
#include <QPointer>
#include <QPushButton>
#include <QProxyStyle>
#include <QSlider>
#include <QSettings>
#include <QSignalBlocker>
#include <QSet>
#include <QStyle>
#include <QStyleOption>
#include <QStyleFactory>
#include <QThread>
#include <QTimer>
#include <QVBoxLayout>
#include <QtGlobal>

namespace
{
    constexpr int ExistingLaunchRole = Qt::UserRole + 1;
    constexpr int MaxDiscoveryVisibleCandidates = 400;

    class StableInputStyle : public QProxyStyle
    {
    public:
        explicit StableInputStyle(QStyle* baseStyle)
            : QProxyStyle(baseStyle)
        {
        }

        int pixelMetric(PixelMetric metric, const QStyleOption* option, const QWidget* widget) const override
        {
            if (metric == PM_FocusFrameHMargin || metric == PM_FocusFrameVMargin)
                return 0;

            if (metric == PM_ButtonShiftVertical || metric == PM_ButtonShiftHorizontal)
                return 0;

            if (metric == PM_DefaultFrameWidth && widget)
            {
                if (widget->inherits("QLineEdit") || widget->inherits("QComboBox"))
                    return 0;
            }

            return QProxyStyle::pixelMetric(metric, option, widget);
        }

        void drawPrimitive(
            PrimitiveElement element,
            const QStyleOption* option,
            QPainter* painter,
            const QWidget* widget = nullptr) const override
        {
            if (element == PE_PanelLineEdit && widget &&
                (widget->inherits("QLineEdit") || widget->inherits("QComboBox")))
            {
                // Completely block drawing of the built-in panel to prevent any "sunken" effect
                return;
            }

            QProxyStyle::drawPrimitive(element, option, painter, widget);
        }

        void drawControl(
            ControlElement element,
            const QStyleOption* option,
            QPainter* painter,
            const QWidget* widget = nullptr) const override
        {
            // Note: CE_LineEdit might not be exposed as a public enum in QStyle in some versions,
            // or it is a mistake. QLineEdit usually draws CE_ShapedFrame or similar.
            // Actually, for QLineEdit, the control element is often just drawing the frame (PE_PanelLineEdit)
            // and then the text is drawn manually or via CE_ShapedFrame?
            // Let's check QCommonStyle.
            // It uses CE_ShapedFrame for line edits in some contexts, or just draws PE_PanelLineEdit.
            // Wait, QLineEdit::paintEvent calls drawControl(CE_ShapedFrame) usually?
            // No, standard QLineEdit uses CE_ShapedFrame.

            if (element == QStyle::CE_ShapedFrame && widget && widget->inherits("QLineEdit"))
            {
                QStyleOptionFrame opt;
                if (const QStyleOptionFrame* frame = qstyleoption_cast<const QStyleOptionFrame*>(option))
                    opt = *frame;
                else
                    opt.QStyleOption::operator=(*option);

                opt.lineWidth = 0;
                opt.midLineWidth = 0;
                opt.features = QStyleOptionFrame::None;

                opt.state &= ~State_Sunken;
                opt.state &= ~State_MouseOver;
                // Keep State_HasFocus

                // Force rect to match widget geometry (in local coordinates)
                // This prevents any shift caused by style metrics
                opt.rect = widget->rect();

                QProxyStyle::drawControl(element, &opt, painter, widget);
                return;
            }

            if (element == QStyle::CE_ComboBoxLabel && widget)
            {
                QStyleOptionComboBox opt;

                if (const QStyleOptionComboBox* combo = qstyleoption_cast<const QStyleOptionComboBox*>(option))
                    opt = *combo;
                else
                    opt.QStyleOption::operator=(*option);

                opt.state &= ~State_Sunken;
                opt.state &= ~State_MouseOver;
                opt.state &= ~State_HasFocus;

                QProxyStyle::drawControl(element, &opt, painter, widget);
                return;
            }

            QProxyStyle::drawControl(element, option, painter, widget);
        }

        QRect subElementRect(SubElement element, const QStyleOption* option, const QWidget* widget) const override
        {
            if (!widget || !option)
                return QProxyStyle::subElementRect(element, option, widget);

            const bool isLineEdit = widget->inherits("QLineEdit");
            const bool isCombo = widget->inherits("QComboBox");

            if (isLineEdit || isCombo)
            {
                // Force strip focus/sunken states for ALL sub-element calculations
                QStyleOption opt = *option;
                opt.state &= ~State_HasFocus;
                opt.state &= ~State_Sunken;
                opt.state &= ~State_MouseOver; // Also strip mouse over to prevent hover effects affecting geometry
                return QProxyStyle::subElementRect(element, &opt, widget);
            }

            return QProxyStyle::subElementRect(element, option, widget);
        }
    };

    class FlatFieldFrame : public QWidget
    {
    public:
        explicit FlatFieldFrame(QWidget* field, QWidget* parent = nullptr)
            : QWidget(parent)
            , field(field)
        {
            setAttribute(Qt::WA_TranslucentBackground, true);
            setMouseTracking(true);
            setFixedHeight(34);

            field->setParent(this);
            field->setAutoFillBackground(false);
            field->installEventFilter(this);
            field->setMouseTracking(true);

            auto* layout = new QHBoxLayout(this);
            layout->setContentsMargins(1, 1, 1, 1);
            layout->setSpacing(0);
            layout->addWidget(field);
        }

    protected:
        bool event(QEvent* ev) override
        {
            if (ev->type() == QEvent::Enter)
            {
                hovered = true;
                update();
            }
            else if (ev->type() == QEvent::Leave)
            {
                hovered = false;
                update();
            }

            return QWidget::event(ev);
        }

        bool eventFilter(QObject* obj, QEvent* ev) override
        {
            if (obj == field)
            {
                if (ev->type() == QEvent::FocusIn)
                {
                    focused = true;
                    update();
                }
                else if (ev->type() == QEvent::FocusOut)
                {
                    focused = false;
                    update();
                }
                else if (ev->type() == QEvent::Enter)
                {
                    hovered = true;
                    update();
                }
                else if (ev->type() == QEvent::Leave)
                {
                    hovered = false;
                    update();
                }
            }

            return QWidget::eventFilter(obj, ev);
        }

        void paintEvent(QPaintEvent* ev) override
        {
            Q_UNUSED(ev);

            QPainter p(this);
            p.setRenderHint(QPainter::Antialiasing, true);

            const QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
            const qreal radius = 10.0;
            const QColor bg(255, 255, 255, 245);
            const QColor borderNormal(15, 23, 42, 28);
            const QColor borderHover(15, 23, 42, 46);
            const QColor borderFocus(59, 130, 246, 210);

            QColor border = borderNormal;
            if (focused)
                border = borderFocus;
            else if (hovered)
                border = borderHover;

            p.setPen(QPen(border, 1.0));
            p.setBrush(bg);
            p.drawRoundedRect(r, radius, radius);
        }

    private:
        QWidget* field = nullptr;
        bool hovered = false;
        bool focused = false;
    };

    QString displayNameForCandidate(const Models::LaunchCandidate& c)
    {
        const QString name = c.name.trimmed();
        if (!name.isEmpty())
            return name;
        return c.filePath.trimmed();
    }

    QString normalizedCandidateKey(const Models::LaunchCandidate& c)
    {
        const QString nameKey = displayNameForCandidate(c).toLower();
        if (!nameKey.isEmpty())
            return nameKey;
        return QFileInfo(c.filePath.trimmed()).fileName().toLower();
    }

    bool candidateHasIcon(const Models::LaunchCandidate& c)
    {
        return !c.iconData.isEmpty() || !c.iconPath.trimmed().isEmpty();
    }

    int candidateQualityScore(const Models::LaunchCandidate& c)
    {
        int score = 0;
        if (candidateHasIcon(c))
            score += 100;
        if (c.filePath.startsWith(QStringLiteral("shell:AppsFolder\\"), Qt::CaseInsensitive))
            score -= 10;

        switch (c.source)
        {
            case Models::LaunchSource::DesktopShortcut:
                score += 40;
                break;
            case Models::LaunchSource::StartMenu:
                score += 30;
                break;
            case Models::LaunchSource::RegistryAppPaths:
                score += 20;
                break;
            case Models::LaunchSource::RegistryUninstall:
                score += 10;
                break;
            case Models::LaunchSource::UwpAppsFolder:
                score += 0;
                break;
            case Models::LaunchSource::ShellPlace:
                score += 50;
                break;
        }

        return score;
    }

    QString stripIconIndex(const QString& iconPath)
    {
        const QString trimmed = iconPath.trimmed();
        const int commaPos = trimmed.lastIndexOf(QLatin1Char(','));
        if (commaPos <= 0)
            return trimmed;
        bool ok = false;
        trimmed.mid(commaPos + 1).toInt(&ok);
        if (!ok)
            return trimmed;
        return trimmed.left(commaPos);
    }

}

ConfigurationWindowDialog::ConfigurationWindowDialog(QWidget* parent)
    : QDialog(parent)
    , nameEdit(new QLineEdit(this))
    , descriptionEdit(new QLineEdit(this))
    , modeCombo(new QComboBox(this))
    , dockSideCombo(new QComboBox(this))
    , dockField(new QWidget(this))
{
    setWindowFlags((windowFlags() | Qt::Tool | Qt::FramelessWindowHint) & ~Qt::WindowContextHelpButtonHint);
    setModal(false);
    setAttribute(Qt::WA_TranslucentBackground, true);
    setObjectName(QStringLiteral("ConfigurationWindowDialog"));

    if (auto* fusion = QStyleFactory::create("Fusion"))
    {
        auto* stableStyle = new StableInputStyle(fusion);
        stableStyle->setParent(this);
        setStyle(stableStyle);
    }

    modeCombo->addItem(QStringLiteral("悬浮"), static_cast<int>(Models::ContainerMode::Hover));
    modeCombo->addItem(QStringLiteral("停靠"), static_cast<int>(Models::ContainerMode::Dock));

    dockSideCombo->addItem(QStringLiteral("左侧"), static_cast<int>(Models::DockSide::Left));
    dockSideCombo->addItem(QStringLiteral("右侧"), static_cast<int>(Models::DockSide::Right));
    dockSideCombo->addItem(QStringLiteral("顶部"), static_cast<int>(Models::DockSide::Top));
    dockSideCombo->addItem(QStringLiteral("底部"), static_cast<int>(Models::DockSide::Bottom));

    nameEdit->setObjectName(QStringLiteral("nameEdit"));
    descriptionEdit->setObjectName(QStringLiteral("descriptionEdit"));
    modeCombo->setObjectName(QStringLiteral("modeCombo"));
    dockSideCombo->setObjectName(QStringLiteral("dockSideCombo"));

    nameEdit->setClearButtonEnabled(false);
    nameEdit->setPlaceholderText(QStringLiteral("例如：工作区 / 游戏 / 编程"));
    descriptionEdit->setClearButtonEnabled(false);
    descriptionEdit->setPlaceholderText(QStringLiteral("可选：简单描述这个容器"));

    nameEdit->setFrame(false);
    nameEdit->setTextMargins(10, 0, 10, 0);
    nameEdit->setStyleSheet(QStringLiteral(
        "QLineEdit {"
        "  border: none;"
        "  background: transparent;"
        "  color: rgba(15, 23, 42, 220);"
        "  selection-background-color: rgba(59, 130, 246, 200);"
        "  selection-color: white;"
        "}"));

    descriptionEdit->setFrame(false);
    descriptionEdit->setTextMargins(10, 0, 10, 0);
    descriptionEdit->setStyleSheet(nameEdit->styleSheet());

    modeCombo->setStyleSheet(QStringLiteral(
        "QComboBox {"
        "  padding: 6px 10px;"
        "  border-radius: 10px;"
        "  background: rgba(15, 23, 42, 6);"
        "  color: rgba(15, 23, 42, 220);"
        "  border: 1px solid rgba(15, 23, 42, 22);"
        "}"
        "QComboBox::drop-down { border: none; width: 24px; }"
        "QComboBox QAbstractItemView {"
        "  background: white;"
        "  color: rgba(15, 23, 42, 230);"
        "  selection-background-color: rgba(59, 130, 246, 30);"
        "  selection-color: rgba(15, 23, 42, 230);"
        "  outline: 0;"
        "}"
        "QComboBox QAbstractItemView::item {"
        "  min-height: 28px;"
        "  color: rgba(15, 23, 42, 230);"
        "}"));

    dockSideCombo->setStyleSheet(modeCombo->styleSheet());

    auto applyComboPopupPalette = [](QComboBox* combo)
    {
        if (!combo || !combo->view())
            return;

        QPalette popupPalette = combo->view()->palette();
        popupPalette.setColor(QPalette::Base, QColor(255, 255, 255));
        popupPalette.setColor(QPalette::Text, QColor(15, 23, 42));
        popupPalette.setColor(QPalette::WindowText, QColor(15, 23, 42));
        popupPalette.setColor(QPalette::Highlight, QColor(59, 130, 246, 30));
        popupPalette.setColor(QPalette::HighlightedText, QColor(15, 23, 42));
        combo->view()->setPalette(popupPalette);
    };

    applyComboPopupPalette(modeCombo);
    applyComboPopupPalette(dockSideCombo);

    auto* card = new QFrame(this);
    card->setObjectName(QStringLiteral("card"));
    card->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    card->setFocusPolicy(Qt::NoFocus);

    auto* shadow = new QGraphicsDropShadowEffect(card);
    shadow->setBlurRadius(24);
    shadow->setOffset(0, 8);
    shadow->setColor(QColor(15, 23, 42, 70));
    card->setGraphicsEffect(shadow);

    auto* content = new QVBoxLayout(card);
    content->setContentsMargins(20, 20, 20, 20);
    content->setSpacing(14);

    auto* title = new QLabel(QStringLiteral("容器设置"), card);
    title->setObjectName(QStringLiteral("title"));

    auto* subtitle = new QLabel(QStringLiteral("设置容器名称、描述与显示方式"), card);
    subtitle->setObjectName(QStringLiteral("subtitle"));

    content->addWidget(title);
    content->addWidget(subtitle);

    auto makeSection = [card](const QString& titleText, const QString& hintText) -> QFrame*
    {
        auto* section = new QFrame(card);
        section->setObjectName(QStringLiteral("sectionCard"));

        auto* layout = new QVBoxLayout(section);
        layout->setContentsMargins(14, 14, 14, 14);
        layout->setSpacing(10);

        auto* title = new QLabel(titleText, section);
        title->setObjectName(QStringLiteral("sectionTitle"));
        layout->addWidget(title);

        if (!hintText.trimmed().isEmpty())
        {
            auto* hint = new QLabel(hintText, section);
            hint->setObjectName(QStringLiteral("sectionHint"));
            hint->setWordWrap(true);
            layout->addWidget(hint);
        }

        return section;
    };

    auto makeFieldRow = [card](const QString& labelText, QWidget* field) -> QWidget*
    {
        auto* row = new QWidget(card);
        auto* layout = new QHBoxLayout(row);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(10);

        auto* label = new QLabel(labelText, row);
        label->setObjectName(QStringLiteral("fieldLabel"));
        label->setFixedWidth(64);

        layout->addWidget(label);
        layout->addWidget(field, 1);
        return row;
    };

    nameEdit->setParent(card);
    descriptionEdit->setParent(card);
    modeCombo->setParent(card);
    dockSideCombo->setParent(card);

    auto* basicSection = makeSection(QStringLiteral("基础信息"), QStringLiteral("给容器一个清晰的名字，并决定它是悬浮显示还是贴边停靠。"));
    auto* basicLayout = qobject_cast<QVBoxLayout*>(basicSection->layout());

    auto* nameField = new FlatFieldFrame(nameEdit, basicSection);
    nameField->setObjectName(QStringLiteral("nameField"));
    basicLayout->addWidget(makeFieldRow(QStringLiteral("名称"), nameField));

    auto* descriptionField = new FlatFieldFrame(descriptionEdit, basicSection);
    descriptionField->setObjectName(QStringLiteral("descriptionField"));
    basicLayout->addWidget(makeFieldRow(QStringLiteral("描述"), descriptionField));

    basicLayout->addWidget(makeFieldRow(QStringLiteral("模式"), modeCombo));

    delete dockField;
    dockField = makeFieldRow(QStringLiteral("停靠"), dockSideCombo);
    basicLayout->addWidget(dockField);

    // Opacity: stored in DockContainer.opacity (0.2 - 1.0).
    opacitySlider = new QSlider(Qt::Horizontal, basicSection);
    opacitySlider->setObjectName(QStringLiteral("opacitySlider"));
    opacitySlider->setRange(20, 100);
    opacitySlider->setFixedHeight(28);
    opacityValueLabel = new QLabel(QStringLiteral("100%"), basicSection);
    opacityValueLabel->setObjectName(QStringLiteral("opacityPill"));
    opacityValueLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    opacityValueLabel->setFixedWidth(54);

    auto* opacityRow = new QWidget(basicSection);
    opacityRow->setObjectName(QStringLiteral("opacityRow"));
    auto* opacityLayout = new QHBoxLayout(opacityRow);
    opacityLayout->setContentsMargins(10, 0, 10, 0);
    opacityLayout->setSpacing(12);
    opacityLayout->addWidget(opacitySlider, 1);
    opacityLayout->addWidget(opacityValueLabel, 0);
    basicLayout->addWidget(makeFieldRow(QStringLiteral("透明度"), opacityRow));

    connect(opacitySlider, &QSlider::valueChanged, this, [this](int v)
    {
        if (opacityValueLabel)
            opacityValueLabel->setText(QStringLiteral("%1%").arg(v));
    });
    content->addWidget(basicSection);

    launcherSection = makeSection(QStringLiteral("应用入口"), QString());
    auto* launcherLayout = qobject_cast<QVBoxLayout*>(launcherSection->layout());

    entryCountLabel = new QLabel(launcherSection);
    entryCountLabel->setObjectName(QStringLiteral("sectionHint"));

    addAppsButton = new QPushButton(QStringLiteral("管理应用入口"), launcherSection);
    addAppsButton->setObjectName(QStringLiteral("rowButton"));
    addAppsButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    addAppsButton->setFixedHeight(40);
    addAppsButton->setFocusPolicy(Qt::NoFocus);

    launcherLayout->addWidget(entryCountLabel);
    launcherLayout->addWidget(addAppsButton);
    content->addWidget(launcherSection);

    auto* saveBtn = new QPushButton(QStringLiteral("保存"), card);
    saveBtn->setObjectName(QStringLiteral("primaryButton"));

    auto* cancelBtn = new QPushButton(QStringLiteral("取消"), card);
    cancelBtn->setObjectName(QStringLiteral("secondaryButton"));

    auto buttons = new QHBoxLayout;
    buttons->addStretch();
    buttons->addWidget(saveBtn);
    buttons->addWidget(cancelBtn);
    content->addLayout(buttons);

    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(14, 14, 14, 14);
    outer->addWidget(card);

    setStyleSheet(QStringLiteral(
        "QWidget#ConfigurationWindowDialog { background: transparent; }"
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
        "QLabel#sectionHint { font-size: 12px; color: rgba(15, 23, 42, 135); }"
        "QLabel#fieldLabel { font-size: 12px; color: rgba(15, 23, 42, 165); }"
        "QWidget#opacityRow {"
        "  border-radius: 12px;"
        "  background: rgba(15, 23, 42, 6);"
        "  border: 1px solid rgba(15, 23, 42, 12);"
        "  min-height: 34px;"
        "}"
        "QWidget#opacityRow:hover { border: 1px solid rgba(59, 130, 246, 120); }"
        "QLabel#opacityPill {"
        "  background: rgba(59, 130, 246, 16);"
        "  color: rgba(37, 99, 235, 230);"
        "  border: 1px solid rgba(59, 130, 246, 55);"
        "  border-radius: 10px;"
        "  padding: 2px 8px;"
        "  font-size: 11px;"
        "  font-weight: 600;"
        "}"
        "QSlider#opacitySlider::groove:horizontal {"
        "  height: 6px;"
        "  border-radius: 3px;"
        "  background: rgba(15, 23, 42, 12);"
        "}"
        "QSlider#opacitySlider::sub-page:horizontal {"
        "  height: 6px;"
        "  border-radius: 3px;"
        "  background: rgba(59, 130, 246, 170);"
        "}"
        "QSlider#opacitySlider::add-page:horizontal {"
        "  height: 6px;"
        "  border-radius: 3px;"
        "  background: rgba(15, 23, 42, 10);"
        "}"
        "QSlider#opacitySlider::handle:horizontal {"
        "  width: 14px;"
        "  margin: -5px 0px;"
        "  border-radius: 7px;"
        "  background: rgba(255, 255, 255, 250);"
        "  border: 1px solid rgba(15, 23, 42, 28);"
        "}"
        "QSlider#opacitySlider::handle:horizontal:hover { border: 1px solid rgba(59, 130, 246, 130); }"
        "QPushButton#selectorCloseButton {"
        "  border: 1px solid rgba(15, 23, 42, 18);"
        "  border-radius: 14px;"
        "  background: rgba(15, 23, 42, 6);"
        "  color: rgba(15, 23, 42, 180);"
        "  font-size: 14px;"
        "  font-weight: 600;"
        "}"
        "QPushButton#selectorCloseButton:hover {"
        "  background: rgba(15, 23, 42, 12);"
        "  color: rgba(15, 23, 42, 220);"
        "}"
        "QFrame#discoverySearchField, QFrame#manualField {"
        "  border-radius: 12px;"
        "  background: rgba(15, 23, 42, 6);"
        "  border: 1px solid rgba(15, 23, 42, 12);"
        "  min-height: 36px;"
        "}"
        "QFrame#discoverySearchField:hover, QFrame#manualField:hover {"
        "  border: 1px solid rgba(59, 130, 246, 120);"
        "}"
        "QPushButton#primaryButton {"
        "  padding: 8px 14px;"
        "  border-radius: 10px;"
        "  background: rgba(59, 130, 246, 235);"
        "  color: white;"
        "  border: 1px solid rgba(59, 130, 246, 210);"
        "}"
        "QPushButton#primaryButton:hover { background: rgba(37, 99, 235, 240); }"
        "QPushButton#secondaryButton {"
        "  padding: 8px 14px;"
        "  border-radius: 10px;"
        "  background: rgba(15, 23, 42, 0);"
        "  color: rgba(15, 23, 42, 200);"
        "  border: 1px solid rgba(15, 23, 42, 40);"
        "}"
        "QPushButton#secondaryButton:hover { background: rgba(15, 23, 42, 18); }"
        "QPushButton#ghostButton {"
        "  padding: 8px 12px;"
        "  border-radius: 10px;"
        "  background: rgba(15, 23, 42, 6);"
        "  color: rgba(15, 23, 42, 125);"
        "  border: 1px solid rgba(15, 23, 42, 22);"
        "}"
        "QPushButton#ghostButton:hover { background: rgba(15, 23, 42, 10); }"
        "QPushButton#rowButton {"
        "  text-align: left;"
        "  padding: 10px 14px;"
        "  border-radius: 12px;"
        "  background: rgba(255, 255, 255, 190);"
        "  color: rgba(15, 23, 42, 210);"
        "  border: 1px solid rgba(15, 23, 42, 18);"
        "}"
        "QPushButton#rowButton:hover { background: rgba(239, 246, 255, 230); }"
        "QListWidget#discoveryList {"
        "  border-radius: 12px;"
        "  background: rgba(15, 23, 42, 4);"
        "  border: 1px solid rgba(15, 23, 42, 14);"
        "  padding: 4px;"
        "}"
        "QListWidget#discoveryList::item {"
        "  padding: 4px 6px;"
        "  min-height: 28px;"
        "  border-radius: 8px;"
        "  color: rgba(15, 23, 42, 220);"
        "}"
        "QListWidget#discoveryList::item:hover {"
        "  background: rgba(15, 23, 42, 6);"
        "}"
        "QListWidget#discoveryList::item:selected {"
        "  background: rgba(59, 130, 246, 24);"
        "  color: rgba(15, 23, 42, 235);"
        "}"
        "QListWidget#discoveryList::indicator { width: 14px; height: 14px; }"
        "QListWidget#discoveryList::indicator:unchecked {"
        "  border: 1px solid rgba(15, 23, 42, 55);"
        "  border-radius: 4px;"
        "  background: rgba(255, 255, 255, 240);"
        "}"
        "QListWidget#discoveryList::indicator:checked {"
        "  border: 1px solid rgba(59, 130, 246, 210);"
        "  border-radius: 4px;"
        "  background: rgba(59, 130, 246, 235);"
        "}"));

    connect(saveBtn, &QPushButton::clicked, this, [this]()
    {
        emit configurationSaved();
    });

    connect(cancelBtn, &QPushButton::clicked, this, [this]()
    {
        emit configurationCancelled();
    });

    connect(modeCombo, &QComboBox::currentIndexChanged, this, [this]()
    {
        refreshDockDirectionVisibility();
    });

    connect(addAppsButton, &QPushButton::clicked, this, [this]()
    {
        openSelector();
    });

    refreshDockDirectionVisibility();
    updateEntryPreview();
}

void ConfigurationWindowDialog::setFromContainer(const Models::DockContainer& container)
{
    nameEdit->setText(container.name);
    descriptionEdit->setText(container.description);

    int modeIndex = modeCombo->findData(static_cast<int>(container.mode));
    if (modeIndex >= 0)
        modeCombo->setCurrentIndex(modeIndex);

    if (container.dockSide.has_value())
    {
        int dockIndex = dockSideCombo->findData(static_cast<int>(*container.dockSide));
        if (dockIndex >= 0)
            dockSideCombo->setCurrentIndex(dockIndex);
    }
    else
    {
        dockSideCombo->setCurrentIndex(0);
    }

    refreshDockDirectionVisibility();

    if (opacitySlider)
    {
        const int v = qBound(20, int(qRound(container.opacity * 100.0)), 100);
        opacitySlider->setValue(v);
    }
}

void ConfigurationWindowDialog::applyToContainer(Models::DockContainer& container) const
{
    container.name = nameEdit->text().trimmed();
    container.description = descriptionEdit->text().trimmed();
    container.mode = static_cast<Models::ContainerMode>(modeCombo->currentData().toInt());

    if (container.mode == Models::ContainerMode::Dock)
        container.dockSide = static_cast<Models::DockSide>(dockSideCombo->currentData().toInt());
    else
        container.dockSide.reset();

    if (opacitySlider)
    {
        const int v = opacitySlider->value();
        container.opacity = qBound(0.2, double(v) / 100.0, 1.0);
    }
}

void ConfigurationWindowDialog::setLauncherSectionVisible(bool visible)
{
    if (launcherSection)
        launcherSection->setVisible(visible);
}

void ConfigurationWindowDialog::setExistingLaunchItems(const QVector<Models::LaunchItem>& items)
{
    existingItems = items;
    emit previewLaunchItemsChanged(previewLaunchItems());
    updateEntryPreview();
    updateSelectorPreview();
}

void ConfigurationWindowDialog::clearPendingLaunchItems()
{
    pendingItems.clear();
    emit previewLaunchItemsChanged(previewLaunchItems());
    updateEntryPreview();
    updateSelectorPreview();
}

QVector<Models::LaunchItem> ConfigurationWindowDialog::pendingLaunchItems() const
{
    return pendingItems;
}

void ConfigurationWindowDialog::refreshDockDirectionVisibility()
{
    const auto mode = static_cast<Models::ContainerMode>(modeCombo->currentData().toInt());
    const bool showDockSide = mode == Models::ContainerMode::Dock;
    dockField->setVisible(showDockSide);
}

void ConfigurationWindowDialog::rebuildDiscoveryList()
{
    if (!discoveryList)
        return;

    const QSignalBlocker blocker(discoveryList);
    const QString q = discoverySearchEdit ? discoverySearchEdit->text().trimmed().toLower() : QString();
    auto shouldShowCandidate = [this, q](const Models::LaunchCandidate& c) -> bool
    {
        const QString key = makeKey(c.filePath, c.arguments);
        if (hiddenCandidateKeys.contains(key))
            return false;

        if (q.isEmpty())
            return true;

        const QString hay = (displayNameForCandidate(c) + QStringLiteral(" ") + c.filePath).toLower();
        return hay.contains(q);
    };

    if (discoveryLoaded && !discoveryLoading && discoveryListPopulated && discoveryList->count() > 0)
    {
        discoveryExistingKeys.clear();
        discoveryPendingKeys.clear();

        for (const auto& it : existingItems)
            discoveryExistingKeys.insert(makeKey(it.filePath, it.arguments));

        for (const auto& it : pendingItems)
            discoveryPendingKeys.insert(makeKey(it.filePath, it.arguments));

        discoveryList->setUpdatesEnabled(false);

        for (int row = 0; row < discoveryList->count(); ++row)
        {
            auto* item = discoveryList->item(row);
            if (!item)
                continue;

            const int candidateIndex = item->data(Qt::UserRole).toInt();
            if (candidateIndex < 0 || candidateIndex >= discoveryCandidates.size())
                continue;

            const auto& c = discoveryCandidates[candidateIndex];
            const QString key = makeKey(c.filePath, c.arguments);
            item->setHidden(!shouldShowCandidate(c));

            const bool isExisting = discoveryExistingKeys.contains(key);
            const bool isPending = discoveryPendingKeys.contains(key);

            Qt::ItemFlags flags = item->flags();
            flags |= Qt::ItemIsUserCheckable;
            flags |= Qt::ItemIsEnabled;
            flags |= Qt::ItemIsSelectable;

            if (isExisting)
            {
                item->setCheckState(Qt::Checked);
            }
            else
            {
                item->setCheckState(isPending ? Qt::Checked : Qt::Unchecked);
            }

            item->setData(ExistingLaunchRole, isExisting);
            item->setFlags(flags);
        }

        discoveryLastQuery = q;
        discoveryList->setUpdatesEnabled(true);
        return;
    }

    if (discoveryListFillTimer)
        discoveryListFillTimer->stop();

    if (discoveryIconFillTimer)
        discoveryIconFillTimer->stop();

    discoveryVisibleCandidateIndices.clear();
    discoveryVisibleFillCursor = 0;
    discoveryIconRowIndices.clear();
    discoveryIconFillCursor = 0;
    discoveryExistingKeys.clear();
    discoveryPendingKeys.clear();
    discoveryListPopulated = false;

    discoveryList->setUpdatesEnabled(false);
    discoveryList->clear();

    if (discoveryLoading && !discoveryLoaded)
    {
        auto* loadingItem = new QListWidgetItem(discoveryList);
        loadingItem->setFlags(Qt::NoItemFlags);

        auto* loadingWidget = new QWidget(discoveryList);
        auto* loadingLayout = new QHBoxLayout(loadingWidget);
        loadingLayout->setContentsMargins(8, 6, 8, 6);
        loadingLayout->setSpacing(8);

        auto* loadingLabel = new QLabel(QStringLiteral("正在加载应用列表..."), loadingWidget);
        loadingLabel->setObjectName(QStringLiteral("sectionHint"));

        auto* loadingBar = new QProgressBar(loadingWidget);
        loadingBar->setRange(0, 0);
        loadingBar->setTextVisible(false);
        loadingBar->setFixedHeight(10);
        loadingBar->setFixedWidth(100);

        loadingLayout->addWidget(loadingLabel);
        loadingLayout->addStretch();
        loadingLayout->addWidget(loadingBar);

        loadingItem->setSizeHint(QSize(0, 34));
        discoveryList->addItem(loadingItem);
        discoveryList->setItemWidget(loadingItem, loadingWidget);
        discoveryList->setUpdatesEnabled(true);
        return;
    }

    for (const auto& it : existingItems)
        discoveryExistingKeys.insert(makeKey(it.filePath, it.arguments));

    for (const auto& it : pendingItems)
        discoveryPendingKeys.insert(makeKey(it.filePath, it.arguments));

    int shown = 0;
    QHash<QString, int> dedupIndexByKey;
    for (int i = 0; i < discoveryCandidates.size(); ++i)
    {
        const auto& c = discoveryCandidates[i];
        const QString key = makeKey(c.filePath, c.arguments);
        if (hiddenCandidateKeys.contains(key))
            continue;

        const QString dedupKey = normalizedCandidateKey(c);
        if (!dedupKey.isEmpty() && dedupIndexByKey.contains(dedupKey))
        {
            const int existingPos = dedupIndexByKey.value(dedupKey);
            const int existingIdx = discoveryVisibleCandidateIndices.value(existingPos, -1);
            if (existingIdx >= 0 && existingIdx < discoveryCandidates.size())
            {
                const auto& existing = discoveryCandidates[existingIdx];
                if (candidateQualityScore(c) > candidateQualityScore(existing))
                    discoveryVisibleCandidateIndices[existingPos] = i;
            }
            continue;
        }

        discoveryVisibleCandidateIndices.push_back(i);
        if (!dedupKey.isEmpty())
            dedupIndexByKey.insert(dedupKey, discoveryVisibleCandidateIndices.size() - 1);
        ++shown;
        if (shown >= MaxDiscoveryVisibleCandidates)
            break;
    }

    discoveryLastQuery = q;
    discoveryList->setUpdatesEnabled(true);

    auto appendDiscoveryItem = [this, &shouldShowCandidate](int candidateIndex)
    {
        if (!discoveryList)
            return;
        if (candidateIndex < 0 || candidateIndex >= discoveryCandidates.size())
            return;

        const auto& c = discoveryCandidates[candidateIndex];
        const QString key = makeKey(c.filePath, c.arguments);
        const bool isExisting = discoveryExistingKeys.contains(key);
        const bool isPending = discoveryPendingKeys.contains(key);

        QIcon icon = style()->standardIcon(QStyle::SP_FileIcon);
        if (!c.iconData.isEmpty())
        {
            QPixmap pix;
            pix.loadFromData(c.iconData);
            if (!pix.isNull())
                icon = QIcon(pix);
        }

        auto* item = new QListWidgetItem(
            icon,
            displayNameForCandidate(c),
            discoveryList);

        item->setData(Qt::UserRole, candidateIndex);
        item->setToolTip(c.filePath);
        item->setHidden(!shouldShowCandidate(c));

        Qt::ItemFlags flags = item->flags();
        flags |= Qt::ItemIsUserCheckable;
        flags |= Qt::ItemIsEnabled;
        flags |= Qt::ItemIsSelectable;

        if (isExisting)
        {
            item->setCheckState(Qt::Checked);
        }
        else
        {
            item->setCheckState(isPending ? Qt::Checked : Qt::Unchecked);
        }

        item->setData(ExistingLaunchRole, isExisting);
        item->setFlags(flags);
    };

    if (discoveryLoaded && !discoveryLoading)
    {
        discoveryList->setUpdatesEnabled(false);
        for (const int candidateIndex : discoveryVisibleCandidateIndices)
            appendDiscoveryItem(candidateIndex);
        discoveryList->setUpdatesEnabled(true);
        discoveryListPopulated = true;
        scheduleIconFill();
        return;
    }

    if (!discoveryListFillTimer)
    {
        discoveryListFillTimer = new QTimer(this);
        discoveryListFillTimer->setInterval(0);

        connect(discoveryListFillTimer, &QTimer::timeout, this, [this, appendDiscoveryItem]()
        {
            if (!discoveryList)
            {
                discoveryListFillTimer->stop();
                return;
            }

            const int batch = 40;
            int done = 0;
            discoveryList->setUpdatesEnabled(false);

            while (discoveryVisibleFillCursor < discoveryVisibleCandidateIndices.size() && done < batch)
            {
                const int candidateIndex = discoveryVisibleCandidateIndices[discoveryVisibleFillCursor++];
                appendDiscoveryItem(candidateIndex);
                ++done;
            }

            discoveryList->setUpdatesEnabled(true);

            if (discoveryVisibleFillCursor >= discoveryVisibleCandidateIndices.size())
            {
                discoveryListFillTimer->stop();
                discoveryListPopulated = true;
                scheduleIconFill();
            }
        });
    }

    if (discoveryListFillTimer)
        discoveryListFillTimer->start();
}

void ConfigurationWindowDialog::addLaunchItemToPending(const Models::LaunchItem& item)
{
    const QString fp = item.filePath.trimmed();
    const QString args = item.arguments.trimmed();
    const QString key = makeKey(fp, args);

    for (const auto& it : existingItems)
    {
        if (makeKey(it.filePath, it.arguments) == key)
            return;
    }

    for (const auto& it : pendingItems)
    {
        if (makeKey(it.filePath, it.arguments) == key)
            return;
    }

    pendingItems.push_back(item);
    emit previewLaunchItemsChanged(previewLaunchItems());
    updateEntryPreview();
    updateSelectorPreview();
}

QVector<Models::LaunchItem> ConfigurationWindowDialog::previewLaunchItems() const
{
    QVector<Models::LaunchItem> out = existingItems;
    out.reserve(existingItems.size() + pendingItems.size());

    for (const auto& it : pendingItems)
        out.push_back(it);

    return out;
}

void ConfigurationWindowDialog::warmupDiscoveryAsync()
{
    if (discoveryLoaded || discoveryLoading)
        return;

    if (!discoveryCandidates.isEmpty())
    {
        discoveryLoaded = true;
        discoveryLoading = false;
        if (selectorDialog && selectorDialog->isVisible())
            rebuildDiscoveryList();
        return;
    }

    discoveryLoading = true;

    if (selectorDialog && selectorDialog->isVisible())
        rebuildDiscoveryList();

    if (discoveryThread)
    {
        discoveryThread->quit();
        discoveryThread = nullptr;
    }

    const QPointer<ConfigurationWindowDialog> self(this);

    discoveryThread = QThread::create([self]()
    {
        AppDiscoveryService discovery;
        QVector<Models::LaunchCandidate> result = discovery.discoverAll();

        if (!self)
            return;

        QMetaObject::invokeMethod(
            self,
            [self, result = std::move(result)]() mutable
            {
                if (!self)
                    return;

                self->discoveryCandidates = std::move(result);
                self->discoveryLoaded = true;
                self->discoveryLoading = false;
                self->discoveryLastQuery.clear();

                if (self->selectorDialog && self->selectorDialog->isVisible())
                {
                    self->rebuildDiscoveryList();
                    self->updateSelectorPreview();
                }
            },
            Qt::QueuedConnection);
    });

    discoveryThread->setPriority(QThread::LowPriority);
    connect(discoveryThread, &QThread::finished, discoveryThread, &QObject::deleteLater);
    connect(discoveryThread, &QObject::destroyed, this, [this]()
    {
        discoveryThread = nullptr;
    });

    discoveryThread->start();
}

void ConfigurationWindowDialog::resetDiscoveryCache()
{
    if (discoverySearchDebounceTimer)
        discoverySearchDebounceTimer->stop();

    if (discoveryListFillTimer)
        discoveryListFillTimer->stop();

    if (discoveryIconFillTimer)
        discoveryIconFillTimer->stop();

    discoveryVisibleCandidateIndices.clear();
    discoveryVisibleFillCursor = 0;
    discoveryIconRowIndices.clear();
    discoveryIconFillCursor = 0;
    discoveryExistingKeys.clear();
    discoveryPendingKeys.clear();
    discoveryLastQuery.clear();
    discoveryListPopulated = false;
    discoveryIconCache.clear();

    if (discoveryThread)
    {
        discoveryThread->quit();
        discoveryThread = nullptr;
    }

    discoveryCandidates.clear();
    discoveryLoaded = false;
    discoveryLoading = false;
    discoveryListPopulated = false;

    if (discoveryList)
        discoveryList->clear();

    if (selectorDialog)
    {
        selectorDialog->hide();
        selectorDialog->deleteLater();
    }

    selectorDialog = nullptr;
    selectorCountLabel = nullptr;
    selectorLoadingLabel = nullptr;
    discoverySearchEdit = nullptr;
    discoveryList = nullptr;
    manualInputEdit = nullptr;
    selectorCancelButton = nullptr;
    selectorSaveButton = nullptr;
    browseFileButton = nullptr;
    browseDirButton = nullptr;
}

void ConfigurationWindowDialog::dismissTransientWindows()
{
    closeSelector();
    hide();
}

void ConfigurationWindowDialog::openSelector()
{
    pendingSnapshot = pendingItems;

    if (!selectorDialog)
    {
        selectorDialog = new QDialog(this);
        selectorDialog->setObjectName(QStringLiteral("ConfigurationWindowDialog"));
        selectorDialog->setWindowFlags(Qt::Tool | Qt::FramelessWindowHint);
        selectorDialog->setWindowModality(Qt::WindowModal);
        selectorDialog->setStyleSheet(styleSheet());
        selectorDialog->setAttribute(Qt::WA_TranslucentBackground, true);
        selectorDialog->setAutoFillBackground(false);

        if (auto* fusion = QStyleFactory::create("Fusion"))
        {
            auto* stableStyle = new StableInputStyle(fusion);
            stableStyle->setParent(selectorDialog);
            selectorDialog->setStyle(stableStyle);
        }

        {
            QPalette pal = selectorDialog->palette();
            pal.setColor(QPalette::Window, QColor(0, 0, 0, 0));
            pal.setColor(QPalette::Base, QColor(255, 255, 255));
            pal.setColor(QPalette::Text, QColor(15, 23, 42));
            pal.setColor(QPalette::Button, QColor(255, 255, 255));
            pal.setColor(QPalette::ButtonText, QColor(15, 23, 42));
            pal.setColor(QPalette::Highlight, QColor(59, 130, 246));
            pal.setColor(QPalette::HighlightedText, QColor(255, 255, 255));
            selectorDialog->setPalette(pal);
        }

        auto* card = new QFrame(selectorDialog);
        card->setObjectName(QStringLiteral("card"));

        auto* content = new QVBoxLayout(card);
        content->setContentsMargins(20, 20, 20, 20);
        content->setSpacing(14);

        auto* title = new QLabel(QStringLiteral("添加应用"), card);
        title->setObjectName(QStringLiteral("title"));

        auto* closeButton = new QPushButton(QStringLiteral("✕"), card);
        closeButton->setObjectName(QStringLiteral("selectorCloseButton"));
        closeButton->setFixedSize(28, 28);
        closeButton->setFocusPolicy(Qt::NoFocus);

        auto* titleRow = new QHBoxLayout;
        titleRow->setContentsMargins(0, 0, 0, 0);
        titleRow->setSpacing(10);
        titleRow->addWidget(title);
        titleRow->addStretch();
        titleRow->addWidget(closeButton);
        content->addLayout(titleRow);

        auto* subtitle = new QLabel(QStringLiteral("勾选即加入容器预览；输入路径、目录或 URL 后会直接加入。"), card);
        subtitle->setObjectName(QStringLiteral("subtitle"));
        subtitle->setWordWrap(true);
        content->addWidget(subtitle);

        selectorCountLabel = new QLabel(card);
        selectorCountLabel->setObjectName(QStringLiteral("sectionHint"));
        selectorCountLabel->setWordWrap(true);
        content->addWidget(selectorCountLabel);

        selectorLoadingLabel = new QLabel(QStringLiteral("正在检索应用，请稍候…"), card);
        selectorLoadingLabel->setObjectName(QStringLiteral("sectionHint"));
        selectorLoadingLabel->setWordWrap(true);
        selectorLoadingLabel->setStyleSheet(QStringLiteral("color: rgba(59, 130, 246, 220);"));
        selectorLoadingLabel->hide();
        content->addWidget(selectorLoadingLabel);

        discoverySearchEdit = new QLineEdit(card);
        discoverySearchEdit->setFrame(false);
        discoverySearchEdit->setTextMargins(10, 0, 10, 0);
        discoverySearchEdit->setPlaceholderText(QStringLiteral("搜索应用名称或路径"));
        discoverySearchEdit->setStyleSheet(QStringLiteral(
            "QLineEdit {"
            "  border: none;"
            "  background: transparent;"
            "  color: rgba(15, 23, 42, 235);"
            "  selection-background-color: rgba(59, 130, 246, 235);"
            "  selection-color: white;"
            "}"));

        auto* discoverySearchField = new FlatFieldFrame(discoverySearchEdit, card);
        discoverySearchField->setObjectName(QStringLiteral("discoverySearchField"));
        content->addWidget(discoverySearchField);

        discoveryList = new QListWidget(card);
        discoveryList->setObjectName(QStringLiteral("discoveryList"));
        discoveryList->setSelectionMode(QAbstractItemView::SingleSelection);
        discoveryList->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
        discoveryList->setContextMenuPolicy(Qt::CustomContextMenu);
        discoveryList->setIconSize(QSize(22, 22));
        discoveryList->setSpacing(2);
        discoveryList->setMinimumHeight(300);

        content->addWidget(discoveryList, 1);

        auto* manualTitle = new QLabel(QStringLiteral("手动添加"), card);
        manualTitle->setObjectName(QStringLiteral("sectionTitle"));
        content->addWidget(manualTitle);

        manualInputEdit = new FileDropLineEdit(card);
        manualInputEdit->setFrame(false);
        manualInputEdit->setTextMargins(10, 0, 10, 0);
        manualInputEdit->setPlaceholderText(QStringLiteral("输入后按回车，或使用下方按钮直接选择"));
        manualInputEdit->setStyleSheet(discoverySearchEdit->styleSheet());

        auto* manualField = new FlatFieldFrame(manualInputEdit, card);
        manualField->setObjectName(QStringLiteral("manualField"));
        content->addWidget(manualField);

        browseFileButton = new QPushButton(QStringLiteral("选择文件"), card);
        browseFileButton->setObjectName(QStringLiteral("ghostButton"));

        browseDirButton = new QPushButton(QStringLiteral("选择目录"), card);
        browseDirButton->setObjectName(QStringLiteral("ghostButton"));

        auto* manualButtonsRow = new QWidget(card);
        auto* manualButtonsLayout = new QHBoxLayout(manualButtonsRow);
        manualButtonsLayout->setContentsMargins(0, 0, 0, 0);
        manualButtonsLayout->setSpacing(10);
        manualButtonsLayout->addWidget(browseFileButton);
        manualButtonsLayout->addWidget(browseDirButton);
        manualButtonsLayout->addStretch();

        content->addWidget(manualButtonsRow);

        selectorSaveButton = new QPushButton(QStringLiteral("完成"), card);
        selectorSaveButton->setObjectName(QStringLiteral("primaryButton"));

        selectorCancelButton = new QPushButton(QStringLiteral("撤销本次更改"), card);
        selectorCancelButton->setObjectName(QStringLiteral("ghostButton"));

        auto* buttons = new QHBoxLayout;
        buttons->addStretch();
        buttons->addWidget(selectorSaveButton);
        buttons->addWidget(selectorCancelButton);
        content->addLayout(buttons);

        auto* outer = new QVBoxLayout(selectorDialog);
        outer->setContentsMargins(14, 14, 14, 14);
        outer->addWidget(card);

        connect(discoverySearchEdit, &QLineEdit::textChanged, this, [this]()
        {
            if (!discoverySearchDebounceTimer)
            {
                discoverySearchDebounceTimer = new QTimer(this);
                discoverySearchDebounceTimer->setSingleShot(true);
                discoverySearchDebounceTimer->setInterval(120);
                connect(discoverySearchDebounceTimer, &QTimer::timeout, this, [this]()
                {
                    rebuildDiscoveryList();
                });
            }

            discoverySearchDebounceTimer->start();
        });

        connect(discoveryList, &QListWidget::itemChanged, this, [this](QListWidgetItem* item)
        {
            if (!item)
                return;

            if (!(item->flags() & Qt::ItemIsUserCheckable))
                return;

            if (item->data(ExistingLaunchRole).toBool())
            {
                const QSignalBlocker blocker(discoveryList);
                item->setCheckState(Qt::Checked);
                return;
            }

            const int idx = item->data(Qt::UserRole).toInt();
            if (idx < 0 || idx >= discoveryCandidates.size())
                return;

            toggleCandidateChecked(idx, item->checkState() == Qt::Checked);
        });

        connect(discoveryList, &QListWidget::customContextMenuRequested, this, [this](const QPoint& pos)
        {
            if (!discoveryList)
                return;

            auto* item = discoveryList->itemAt(pos);
            if (!item)
                return;

            const int idx = item->data(Qt::UserRole).toInt();
            if (idx < 0 || idx >= discoveryCandidates.size())
                return;

            if (!(item->flags() & Qt::ItemIsEnabled))
                return;

            const auto& c = discoveryCandidates[idx];
            const QString key = makeKey(c.filePath, c.arguments);
            if (key.isEmpty())
                return;

            QMenu menu(discoveryList);
            QAction* hideAct = menu.addAction(QStringLiteral("隐藏此应用"));
            QAction* chosen = menu.exec(discoveryList->viewport()->mapToGlobal(pos));
            if (chosen != hideAct)
                return;

            hiddenCandidateKeys.insert(key);

            QSettings settings(QStringLiteral("EdgeDock"), QStringLiteral("DeskDock"));
            settings.setValue(QStringLiteral("hidden_launch_keys"), QStringList(hiddenCandidateKeys.values()));

            removePendingByKey(key);
            rebuildDiscoveryList();
        });

        connect(selectorCancelButton, &QPushButton::clicked, this, [this]()
        {
            pendingItems = pendingSnapshot;
            emit previewLaunchItemsChanged(previewLaunchItems());
            updateEntryPreview();
            updateSelectorPreview();
            closeSelector();
        });

        connect(closeButton, &QPushButton::clicked, this, [this]()
        {
            pendingItems = pendingSnapshot;
            emit previewLaunchItemsChanged(previewLaunchItems());
            updateEntryPreview();
            updateSelectorPreview();
            closeSelector();
        });

        connect(selectorSaveButton, &QPushButton::clicked, this, [this]()
        {
            pendingSnapshot = pendingItems;
            closeSelector();
        });

        connect(browseFileButton, &QPushButton::clicked, this, [this]()
        {
            // Windows 原生文件对话框可能会记住上一次使用的过滤器；如果上次停留在“应用/快捷方式”，
            // 这次看起来就会像“图片/文档都消失了”。这里显式指定默认 filter 为“所有文件”。
            const QString allFilesFilter = QStringLiteral("所有文件 (*.*)");
            const QString filter = allFilesFilter + QStringLiteral(";;")
                + QStringLiteral("应用/快捷方式 (*.exe *.lnk *.bat *.cmd)") + QStringLiteral(";;")
                + QStringLiteral("可执行文件 (*.exe)") + QStringLiteral(";;")
                + QStringLiteral("快捷方式 (*.lnk)") + QStringLiteral(";;")
                + QStringLiteral("图片 (*.png *.jpg *.jpeg *.bmp *.gif *.webp *.ico)");

            QString selectedFilter = allFilesFilter; // Qt: 既可作为初始选中项，也会回填为最终选中项
            const QStringList chosen = QFileDialog::getOpenFileNames(
                selectorDialog, QStringLiteral("选择应用或文件"), QString(), filter, &selectedFilter);
            if (chosen.isEmpty() || !manualInputEdit)
                return;

            for (const auto& p : chosen)
            {
                const QString path = QDir::toNativeSeparators(p);
                if (path.trimmed().isEmpty())
                    continue;
                manualInputEdit->setText(path);
                tryAddManualInput();
            }
        });

        connect(browseDirButton, &QPushButton::clicked, this, [this]()
        {
            const QString chosen = QFileDialog::getExistingDirectory(selectorDialog, QStringLiteral("选择目录"));
            if (!chosen.isEmpty() && manualInputEdit)
            {
                manualInputEdit->setText(QDir::toNativeSeparators(chosen));
                tryAddManualInput();
            }
        });

        connect(manualInputEdit, &QLineEdit::returnPressed, this, [this]()
        {
            tryAddManualInput();
        });

        if (manualInputEdit)
        {
            auto* drop = static_cast<FileDropLineEdit*>(manualInputEdit);
            drop->setOnFileDropped([this](const QString&) { tryAddManualInput(); });
        }

        connect(selectorDialog, &QDialog::rejected, this, [this]()
        {
            pendingItems = pendingSnapshot;
            emit previewLaunchItemsChanged(previewLaunchItems());
            updateEntryPreview();
            updateSelectorPreview();
        });
    }

    if (!hiddenCandidateKeysLoaded)
    {
        QSettings settings(QStringLiteral("EdgeDock"), QStringLiteral("DeskDock"));
        const QStringList list = settings.value(QStringLiteral("hidden_launch_keys")).toStringList();

        for (const auto& k : list)
        {
            const QString kk = k.trimmed();
            if (!kk.isEmpty())
                hiddenCandidateKeys.insert(kk);
        }

        hiddenCandidateKeysLoaded = true;
    }

    positionSelectorDialog();
    updateSelectorPreview();
    selectorDialog->show();
    selectorDialog->raise();
    selectorDialog->activateWindow();
    QTimer::singleShot(0, this, [this]()
    {
        updateSelectorPreview();
        ensureDiscoveryListReady();
    });
}

void ConfigurationWindowDialog::closeSelector()
{
    if (discoverySearchDebounceTimer)
        discoverySearchDebounceTimer->stop();

    if (discoveryListFillTimer)
        discoveryListFillTimer->stop();
    if (discoveryIconFillTimer)
        discoveryIconFillTimer->stop();

    if (discoverySearchEdit)
    {
        const QSignalBlocker blocker(discoverySearchEdit);
        discoverySearchEdit->clear();
    }
    if (manualInputEdit)
        manualInputEdit->clear();
    if (discoveryList)
        discoveryList->clearSelection();
    discoveryLastQuery.clear();

    if (selectorDialog)
        selectorDialog->hide();
}

void ConfigurationWindowDialog::hideEvent(QHideEvent* event)
{
    closeSelector();
    QDialog::hideEvent(event);
    emit dialogHidden();
}

void ConfigurationWindowDialog::positionSelectorDialog()
{
    if (!selectorDialog)
        return;

    const QRect dialogGlobalRect = frameGeometry();
    const QPoint globalPos(dialogGlobalRect.right() + 2, dialogGlobalRect.top());
    QScreen* screen = QGuiApplication::screenAt(globalPos);
    if (!screen)
        screen = QGuiApplication::screenAt(dialogGlobalRect.center());
    if (!screen)
        screen = QGuiApplication::primaryScreen();

    QRect available = screen ? screen->availableGeometry() : QRect(0, 0, 1280, 720);
    available.adjust(12, 12, -12, -12);

    QSize desiredSize = selectorDialog->size();
    if (!selectorDialog->isVisible() || !desiredSize.isValid() || desiredSize.isEmpty())
    {
        desiredSize = selectorDialog->sizeHint().expandedTo(QSize(520, qMax(height(), 560)));
    }

    if (desiredSize.width() > available.width())
        desiredSize.setWidth(available.width());

    selectorDialog->resize(desiredSize);

    int x = globalPos.x();
    int y = dialogGlobalRect.top();

    if (x + desiredSize.width() > available.right() + 1)
        x = dialogGlobalRect.left() - 2 - desiredSize.width();
    if (x < available.left())
        x = available.left();

    if (y + desiredSize.height() > available.bottom() + 1)
        y = available.bottom() + 1 - desiredSize.height();
    if (y < available.top())
        y = available.top();

    selectorDialog->move(QPoint(x, y));
}

void ConfigurationWindowDialog::moveEvent(QMoveEvent* event)
{
    QDialog::moveEvent(event);

    if (selectorDialog && selectorDialog->isVisible())
        positionSelectorDialog();
}

void ConfigurationWindowDialog::resizeEvent(QResizeEvent* event)
{
    QDialog::resizeEvent(event);

    if (selectorDialog && selectorDialog->isVisible())
        positionSelectorDialog();
}

void ConfigurationWindowDialog::ensureDiscoveryListReady()
{
    if (!discoveryLoaded && !discoveryLoading)
        warmupDiscoveryAsync();
    rebuildDiscoveryList();
}

void ConfigurationWindowDialog::updateEntryPreview()
{
    if (!entryCountLabel)
        return;

    const QVector<Models::LaunchItem> items = previewLaunchItems();
    entryCountLabel->setText(QStringLiteral("当前共 %1 个入口。增删结果会实时显示在容器中。").arg(items.size()));
}

void ConfigurationWindowDialog::updateSelectorPreview()
{
    if (!selectorCountLabel)
        return;

    selectorCountLabel->setText(QStringLiteral("本次新增 %1 项。勾选列表会立刻反映到容器预览，点击“完成”保留，点击“撤销本次更改”恢复打开前状态。").arg(pendingItems.size()));

    if (selectorLoadingLabel)
        selectorLoadingLabel->setVisible(discoveryLoading && !discoveryLoaded);
}

void ConfigurationWindowDialog::toggleCandidateChecked(int candidateIndex, bool checked)
{
    if (candidateIndex < 0 || candidateIndex >= discoveryCandidates.size())
        return;

    const auto& c = discoveryCandidates[candidateIndex];
    const QString key = makeKey(c.filePath, c.arguments);

    if (checked)
    {
        Models::LaunchItem li;
        li.id = QUuid::createUuid();
        li.name = c.name.trimmed();
        li.filePath = c.filePath.trimmed();
        li.arguments = c.arguments.trimmed();
        li.workingDirectory = c.workingDirectory.trimmed();
        li.iconPath = c.iconPath.trimmed();
        li.iconData = c.iconData;
        li.createdAt = QDateTime::currentDateTimeUtc();
        li.updatedAt = QDateTime::currentDateTimeUtc();
        addLaunchItemToPending(li);
    }
    else
    {
        removePendingByKey(key);
    }
}

void ConfigurationWindowDialog::tryAddManualInput()
{
    if (!manualInputEdit)
        return;

    UserLaunchItemImportService importer;
    auto created = importer.tryCreateFromUserInput(manualInputEdit->text());

    if (!created.has_value())
        return;

    created->id = QUuid::createUuid();
    addLaunchItemToPending(*created);
    manualInputEdit->clear();
    rebuildDiscoveryList();
}

void ConfigurationWindowDialog::removePendingByKey(const QString& key)
{
    bool removed = false;

    for (int i = pendingItems.size() - 1; i >= 0; --i)
    {
        if (makeKey(pendingItems[i].filePath, pendingItems[i].arguments) == key)
        {
            pendingItems.removeAt(i);
            removed = true;
        }
    }

    if (!removed)
        return;

    emit previewLaunchItemsChanged(previewLaunchItems());
    updateEntryPreview();
    updateSelectorPreview();
}

QString ConfigurationWindowDialog::makeKey(const QString& filePath, const QString& args) const
{
    const QString fp = QDir::fromNativeSeparators(filePath.trimmed()).toLower();
    const QString a = args.trimmed();
    return fp + QStringLiteral("||") + a;
}

void ConfigurationWindowDialog::scheduleIconFill()
{
    if (!discoveryList || !discoveryLoaded || discoveryCandidates.isEmpty())
        return;

    if (discoveryIconFillTimer)
        discoveryIconFillTimer->stop();

    discoveryIconRowIndices.clear();
    discoveryIconFillCursor = 0;

    const int rows = discoveryList->count();
    discoveryIconRowIndices.reserve(rows);

    auto resolveIconSource = [this](const Models::LaunchCandidate& c, QString& outCacheKey, QString& outProviderPath, QByteArray& outData) -> bool
    {
        outCacheKey.clear();
        outProviderPath.clear();
        outData.clear();

        const QByteArray data = c.iconData;
        if (!data.isEmpty())
        {
            const QByteArray digest = QCryptographicHash::hash(data, QCryptographicHash::Sha1).toHex();
            outCacheKey = QStringLiteral("data:") + QString::fromLatin1(digest);
            outData = data;
            return true;
        }

        auto cleanPath = [](QString p) -> QString
        {
            p = p.trimmed();
            if (p.size() >= 2 && p.startsWith('"') && p.endsWith('"'))
                p = p.mid(1, p.size() - 2);

            // Support "path,index" form.
            const int comma = p.lastIndexOf(',');
            if (comma > 0)
            {
                bool ok = false;
                p.mid(comma + 1).trimmed().toInt(&ok);
                if (ok)
                    p = p.left(comma).trimmed();
            }
            return p;
        };

        QString iconPath = cleanPath(c.iconPath);
        if (!iconPath.isEmpty())
        {
            QFileInfo fi(iconPath);
            if (fi.exists())
            {
                const QString abs = QDir::fromNativeSeparators(fi.absoluteFilePath());
                outCacheKey = QStringLiteral("path:") + abs.toLower();
                outProviderPath = fi.absoluteFilePath();
                return true;
            }
            // Virtual AppsFolder target (not a real file).
            if (iconPath.startsWith(QStringLiteral("shell:AppsFolder\\"), Qt::CaseInsensitive) ||
                iconPath.startsWith(QStringLiteral("shell:AppsFolder/"), Qt::CaseInsensitive))
            {
                outCacheKey = QStringLiteral("appsfolder:") + iconPath.toLower();
                outProviderPath = iconPath;
                return true;
            }
            if (iconPath.startsWith(QStringLiteral("shell:"), Qt::CaseInsensitive) ||
                iconPath.startsWith(QStringLiteral("::{"), Qt::CaseInsensitive))
            {
                outCacheKey = QStringLiteral("shell:") + iconPath.toLower();
                outProviderPath = iconPath;
                return true;
            }
        }

        const QString fp = cleanPath(c.filePath);
        QFileInfo fi(fp);
        if (fi.exists())
        {
            const QString abs = QDir::fromNativeSeparators(fi.absoluteFilePath());
            outCacheKey = QStringLiteral("path:") + abs.toLower();
            outProviderPath = fi.absoluteFilePath();
            return true;
        }
        if (fp.startsWith(QStringLiteral("shell:AppsFolder\\"), Qt::CaseInsensitive) ||
            fp.startsWith(QStringLiteral("shell:AppsFolder/"), Qt::CaseInsensitive))
        {
            outCacheKey = QStringLiteral("appsfolder:") + fp.toLower();
            outProviderPath = fp;
            return true;
        }
        if (fp.startsWith(QStringLiteral("shell:"), Qt::CaseInsensitive) ||
            fp.startsWith(QStringLiteral("::{"), Qt::CaseInsensitive))
        {
            outCacheKey = QStringLiteral("shell:") + fp.toLower();
            outProviderPath = fp;
            return true;
        }

        return false;
    };

    for (int row = 0; row < rows; ++row)
    {
        auto* item = discoveryList->item(row);
        if (!item)
            continue;

        if (!(item->flags() & Qt::ItemIsEnabled))
            continue;

        const int candidateIndex = item->data(Qt::UserRole).toInt();
        if (candidateIndex < 0 || candidateIndex >= discoveryCandidates.size())
            continue;

        const auto& c = discoveryCandidates[candidateIndex];
        QString cacheKey;
        QString providerPath;
        QByteArray iconData;
        if (!resolveIconSource(c, cacheKey, providerPath, iconData))
            continue;

        if (discoveryIconCache.contains(cacheKey))
        {
            item->setIcon(discoveryIconCache.value(cacheKey));
            continue;
        }

        discoveryIconRowIndices.push_back(row);
    }

    if (discoveryIconRowIndices.isEmpty())
        return;

    if (!discoveryIconFillTimer)
    {
        discoveryIconFillTimer = new QTimer(this);
        discoveryIconFillTimer->setInterval(0);

        connect(discoveryIconFillTimer, &QTimer::timeout, this, [this, resolveIconSource]()
        {
            if (!discoveryList)
            {
                discoveryIconFillTimer->stop();
                return;
            }

            static QFileIconProvider provider;
            const QIcon genericIcon = style()->standardIcon(QStyle::SP_FileIcon);
            const int batch = 8;
            int done = 0;

            while (discoveryIconFillCursor < discoveryIconRowIndices.size() && done < batch)
            {
                const int row = discoveryIconRowIndices[discoveryIconFillCursor++];
                auto* item = discoveryList->item(row);
                if (!item)
                    continue;

                if (item->isHidden())
                    continue;

                const int candidateIndex = item->data(Qt::UserRole).toInt();
                if (candidateIndex < 0 || candidateIndex >= discoveryCandidates.size())
                    continue;

                const auto& c = discoveryCandidates[candidateIndex];
                QString cacheKey;
                QString providerPath;
                QByteArray iconData;
                if (!resolveIconSource(c, cacheKey, providerPath, iconData))
                    continue;

                if (discoveryIconCache.contains(cacheKey))
                {
                    const QIcon cached = discoveryIconCache.value(cacheKey);
                    item->setIcon(cached);

                    ++done;
                    continue;
                }

                QIcon icon;
                if (!iconData.isEmpty())
                {
                    QPixmap pix;
                    if (pix.loadFromData(iconData))
                        icon = QIcon(pix);
                    else
                    {
                        pix = Utils::decodeRasterWithWic(iconData, 64);
                        if (!pix.isNull())
                            icon = QIcon(pix);
                    }
                }
                else if (!providerPath.isEmpty())
                {
                    QFileInfo fi(providerPath);
                    if (fi.exists())
                    {
                        const QString suffix = fi.suffix().toLower();
                        if (suffix == QStringLiteral("ico"))
                        {
                            QPixmap loaded;
                            if (loaded.load(fi.absoluteFilePath()))
                                icon = QIcon(loaded);
                        }
                        const bool isImage = (suffix == QStringLiteral("png") || suffix == QStringLiteral("jpg") || suffix == QStringLiteral("jpeg")
                            || suffix == QStringLiteral("bmp") || suffix == QStringLiteral("gif") || suffix == QStringLiteral("webp")
                            || suffix == QStringLiteral("tif") || suffix == QStringLiteral("tiff"));
                        if (suffix == QStringLiteral("exe") || suffix == QStringLiteral("dll") || suffix == QStringLiteral("ico") || isImage)
                        {
                            QPixmap extracted = Utils::extractFileIconPixmap(fi.absoluteFilePath(), 64);
                            if (!extracted.isNull())
                                icon = QIcon(extracted);
                        }

                        if (icon.isNull())
                            icon = provider.icon(fi);
                    }
                    else if (providerPath.startsWith(QStringLiteral("shell:AppsFolder\\"), Qt::CaseInsensitive) ||
                             providerPath.startsWith(QStringLiteral("shell:AppsFolder/"), Qt::CaseInsensitive))
                    {
                        QPixmap extracted = Utils::extractAppsFolderIconPixmap(providerPath, 64);
                        if (!extracted.isNull())
                            icon = QIcon(extracted);
                    }
                    else if (providerPath.startsWith(QStringLiteral("shell:"), Qt::CaseInsensitive) ||
                             providerPath.startsWith(QStringLiteral("::{"), Qt::CaseInsensitive))
                    {
                        QPixmap extracted = Utils::extractShellParsingNameIconPixmap(providerPath, 64);
                        if (!extracted.isNull())
                            icon = QIcon(extracted);
                    }
                }

                if (icon.isNull())
                    icon = genericIcon;

                discoveryIconCache.insert(cacheKey, icon);
                item->setIcon(icon);

                ++done;
            }

            if (discoveryIconFillCursor >= discoveryIconRowIndices.size())
                discoveryIconFillTimer->stop();
        });
    }

    discoveryIconFillTimer->start();
}
