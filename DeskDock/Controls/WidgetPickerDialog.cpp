#include "Controls/WidgetPickerDialog.h"

#include <QAbstractItemView>
#include <QApplication>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QPainter>
#include <QPushButton>
#include <QScrollBar>
#include <QStyle>
#include <QVBoxLayout>

namespace
{
    constexpr int kDialogMinWidth = 860;
    constexpr int kDialogMinHeight = 520;
    constexpr int kCardWidth = 260;
    constexpr int kCardHeight = 86;
    constexpr int kCardIconPx = 22;

    class CardWidget : public QFrame
    {
    public:
        explicit CardWidget(const WidgetPickerDialog::WidgetOption& option, QWidget* parent = nullptr)
            : QFrame(parent)
        {
            setFrameShape(QFrame::StyledPanel);
            setFrameShadow(QFrame::Raised);
            setLineWidth(1);
            setAutoFillBackground(true);

            auto* root = new QHBoxLayout(this);
            root->setContentsMargins(12, 10, 12, 10);
            root->setSpacing(10);

            iconLabel = new QLabel(this);
            iconLabel->setFixedSize(kCardIconPx + 10, kCardIconPx + 10);
            iconLabel->setAlignment(Qt::AlignCenter);

            QIcon icon;
            if (!option.iconResourcePath.trimmed().isEmpty())
                icon = QIcon(option.iconResourcePath);
            if (icon.isNull())
                icon = qApp->style()->standardIcon(QStyle::SP_FileIcon);

            iconLabel->setPixmap(icon.pixmap(kCardIconPx, kCardIconPx));

            auto* textCol = new QVBoxLayout();
            textCol->setContentsMargins(0, 0, 0, 0);
            textCol->setSpacing(3);

            titleLabel = new QLabel(option.displayName, this);
            titleLabel->setObjectName(QStringLiteral("WidgetPickerCardTitle"));
            titleLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
            titleLabel->setTextInteractionFlags(Qt::NoTextInteraction);
            titleLabel->setWordWrap(false);
            titleLabel->setMinimumHeight(18);

            descLabel = new QLabel(option.description, this);
            descLabel->setObjectName(QStringLiteral("WidgetPickerCardDesc"));
            descLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
            descLabel->setTextInteractionFlags(Qt::NoTextInteraction);
            descLabel->setWordWrap(true);

            textCol->addWidget(titleLabel);
            textCol->addWidget(descLabel, 1);

            root->addWidget(iconLabel, 0, Qt::AlignTop);
            root->addLayout(textCol, 1);

            updatePalette();
        }

        void setSelectedVisual(bool selected)
        {
            if (selected == isSelected)
                return;
            isSelected = selected;
            updatePalette();
        }

    private:
        void updatePalette()
        {
            QPalette p = palette();
            p.setColor(QPalette::Window, isSelected ? QColor(239, 246, 255) : QColor(255, 255, 255));
            setPalette(p);
        }

        QLabel* iconLabel = nullptr;
        QLabel* titleLabel = nullptr;
        QLabel* descLabel = nullptr;
        bool isSelected = false;
    };

    WidgetPickerDialog::WidgetOption makeOption(
        const QString& typeId,
        const QString& displayName,
        const QString& description,
        const QString& iconResourcePath = QString())
    {
        WidgetPickerDialog::WidgetOption o;
        o.typeId = typeId;
        o.displayName = displayName;
        o.description = description;
        o.iconResourcePath = iconResourcePath;
        return o;
    }
}

WidgetPickerDialog::WidgetPickerDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("添加组件"));
    setModal(true);
    setMinimumSize(kDialogMinWidth, kDialogMinHeight);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(18, 16, 18, 16);
    root->setSpacing(12);

    auto* headerRow = new QHBoxLayout();
    headerRow->setContentsMargins(0, 0, 0, 0);
    headerRow->setSpacing(10);

    auto* titleCol = new QVBoxLayout();
    titleCol->setContentsMargins(0, 0, 0, 0);
    titleCol->setSpacing(2);

    auto* title = new QLabel(QStringLiteral("选择一个组件"), this);

    auto* subtitle = new QLabel(QStringLiteral("选中后点击“添加”，随后在桌面绘制组件容器区域。"), this);

    titleCol->addWidget(title);
    titleCol->addWidget(subtitle);

    searchEdit = new QLineEdit(this);
    searchEdit->setPlaceholderText(QStringLiteral("搜索组件…"));
    searchEdit->setFixedHeight(34);

    headerRow->addLayout(titleCol, 0);
    headerRow->addStretch(1);
    headerRow->addWidget(searchEdit, 0, Qt::AlignVCenter);
    root->addLayout(headerRow);

    list = new QListWidget(this);
    list->setObjectName(QStringLiteral("WidgetPickerList"));
    list->setViewMode(QListView::IconMode);
    list->setResizeMode(QListView::Adjust);
    list->setMovement(QListView::Static);
    list->setSelectionMode(QAbstractItemView::SingleSelection);
    list->setSpacing(10);
    list->setUniformItemSizes(false);
    list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    root->addWidget(list, 1);

    auto* footerRow = new QHBoxLayout();
    footerRow->setContentsMargins(0, 0, 0, 0);
    footerRow->setSpacing(10);

    cancelButton = new QPushButton(QStringLiteral("取消"), this);
    addButton = new QPushButton(QStringLiteral("添加"), this);
    cancelButton->setFixedHeight(34);
    addButton->setFixedHeight(34);

    footerRow->addStretch(1);
    footerRow->addWidget(cancelButton);
    footerRow->addWidget(addButton);
    root->addLayout(footerRow);

    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    connect(addButton, &QPushButton::clicked, this, &QDialog::accept);

    connect(searchEdit, &QLineEdit::textChanged, this, [this](const QString& text)
    {
        applyFilter(text);
    });
    connect(list, &QListWidget::itemSelectionChanged, this, [this]()
    {
        updateButtons();
        for (int i = 0; i < list->count(); ++i)
        {
            auto* it = list->item(i);
            if (!it)
                continue;
            auto* w = list->itemWidget(it);
            auto* card = dynamic_cast<CardWidget*>(w);
            if (!card)
                continue;
            card->setSelectedVisual(it->isSelected());
        }
    });
    connect(list, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem*)
    {
        if (!selectedTypeId().isEmpty())
            accept();
    });

    setAvailableWidgets({
        makeOption(QStringLiteral("now_playing"), QStringLiteral("正在播放"), QStringLiteral("零件化组合：容器画布 + 可选零件（至少包含“上一首/播放/下一首”）。")),
    });
}

void WidgetPickerDialog::setAvailableWidgets(const QVector<WidgetOption>& options)
{
    allOptions = options;
    if (searchEdit)
        searchEdit->setVisible(allOptions.size() > 1);
    rebuildList();
    applyFilter(searchEdit ? searchEdit->text() : QString());
}

QString WidgetPickerDialog::selectedTypeId() const
{
    if (!list)
        return QString();
    auto selected = list->selectedItems();
    if (selected.isEmpty())
        return QString();
    auto* it = selected.first();
    if (!it)
        return QString();
    return it->data(Qt::UserRole).toString();
}

void WidgetPickerDialog::rebuildList()
{
    if (!list)
        return;

    list->clear();
    visibleOptionIndices.clear();
    visibleOptionIndices.reserve(allOptions.size());

    for (int i = 0; i < allOptions.size(); ++i)
    {
        visibleOptionIndices.push_back(i);
        const auto& o = allOptions[i];

        auto* item = new QListWidgetItem(list);
        item->setData(Qt::UserRole, o.typeId);
        item->setSizeHint(QSize(kCardWidth, kCardHeight));
        item->setFlags((item->flags() | Qt::ItemIsSelectable | Qt::ItemIsEnabled) & ~Qt::ItemIsEditable);

        auto* card = new CardWidget(o, list);
        list->addItem(item);
        list->setItemWidget(item, card);
    }

    list->setGridSize(QSize(kCardWidth + list->spacing(), kCardHeight + list->spacing()));
    updateButtons();
}

void WidgetPickerDialog::applyFilter(const QString& query)
{
    if (!list)
        return;

    const QString q = query.trimmed();
    for (int i = 0; i < list->count(); ++i)
    {
        auto* it = list->item(i);
        if (!it)
            continue;

        const QString typeId = it->data(Qt::UserRole).toString();
        const auto match = [&]()
        {
            if (q.isEmpty())
                return true;
            for (const auto& o : allOptions)
            {
                if (o.typeId != typeId)
                    continue;
                return o.displayName.contains(q, Qt::CaseInsensitive) ||
                       o.description.contains(q, Qt::CaseInsensitive) ||
                       o.typeId.contains(q, Qt::CaseInsensitive);
            }
            return false;
        }();

        it->setHidden(!match);
    }

    updateButtons();
}

void WidgetPickerDialog::updateButtons()
{
    if (!addButton)
        return;
    addButton->setEnabled(!selectedTypeId().isEmpty());
}
