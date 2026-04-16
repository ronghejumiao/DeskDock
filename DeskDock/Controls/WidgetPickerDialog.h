#pragma once

#include <QDialog>
#include <QString>
#include <QVector>

class QListWidget;
class QLineEdit;
class QPushButton;

class WidgetPickerDialog : public QDialog
{
    Q_OBJECT

public:
    struct WidgetOption
    {
        QString typeId;
        QString displayName;
        QString description;
        QString iconResourcePath;
    };

    explicit WidgetPickerDialog(QWidget* parent = nullptr);

    void setAvailableWidgets(const QVector<WidgetOption>& options);
    QString selectedTypeId() const;

private:
    void rebuildList();
    void applyFilter(const QString& query);
    void updateButtons();

    QVector<WidgetOption> allOptions;
    QVector<int> visibleOptionIndices;

    QLineEdit* searchEdit = nullptr;
    QListWidget* list = nullptr;
    QPushButton* cancelButton = nullptr;
    QPushButton* addButton = nullptr;
};
