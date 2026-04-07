#pragma once

#include <QWidget>

class QPushButton;
class QGraphicsOpacityEffect;
class QWidget;

class ButtonContainerWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ButtonContainerWidget(QWidget* parent = nullptr);
    bool isEditMode() const;
    void setEditMode(bool value, bool animated = true);

signals:
    void editModeChanged(bool value);
    void addContainerClicked();
    void editContainerClicked();
    void addContainerToggled(bool checked);
    void editContainerToggled(bool checked);
    void settingsClicked();
    void exitClicked();

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    void applyMode(bool value, bool animated);
    void layoutPanels();

    int paddingPx = 8;
    int spacingPx = 7;
    int buttonSizePx = 35;
    int iconSizePx = 15;

    bool editMode = false;
    bool animating = false;

    QWidget* normalPanel = nullptr;
    QWidget* editPanel = nullptr;

    QGraphicsOpacityEffect* normalOpacity = nullptr;
    QGraphicsOpacityEffect* editOpacity = nullptr;

    QPushButton* editButton = nullptr;
    QPushButton* settingsButton = nullptr;
    QPushButton* exitButton = nullptr;
    QPushButton* addContainerButton = nullptr;
    QPushButton* editContainerButton = nullptr;
    QPushButton* backButton = nullptr;
};
