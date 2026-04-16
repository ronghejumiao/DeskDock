#pragma once

#include "Models/DockContainer.h"
#include "Models/LaunchCandidate.h"
#include "Models/LaunchItem.h"
#include <QDialog>
#include <QHash>
#include <QIcon>
#include <QSet>
#include <QVector>

class QComboBox;
class QLineEdit;
class QListWidget;
class QTimer;
class QWidget;
class QMoveEvent;
class QResizeEvent;
class QHideEvent;

class ConfigurationWindowDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ConfigurationWindowDialog(QWidget* parent = nullptr);

    void setFromContainer(const Models::DockContainer& container);
    void applyToContainer(Models::DockContainer& container) const;
    void setLauncherSectionVisible(bool visible);

    void setExistingLaunchItems(const QVector<Models::LaunchItem>& items);
    void clearPendingLaunchItems();
    QVector<Models::LaunchItem> pendingLaunchItems() const;

    void warmupDiscoveryAsync();
    void resetDiscoveryCache();
    void dismissTransientWindows();

signals:
    void configurationSaved();
    void configurationCancelled();
    void dialogHidden();
    void previewLaunchItemsChanged(const QVector<Models::LaunchItem>& items);

protected:
    void hideEvent(QHideEvent* event) override;
    void moveEvent(QMoveEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void refreshDockDirectionVisibility();
    void positionSelectorDialog();
    void openSelector();
    void closeSelector();
    void ensureDiscoveryListReady();
    void rebuildDiscoveryList();
    void updateEntryPreview();
    void updateSelectorPreview();
    void toggleCandidateChecked(int candidateIndex, bool checked);
    void tryAddManualInput();
    void scheduleIconFill();
    void addLaunchItemToPending(const Models::LaunchItem& item);
    void removePendingByKey(const QString& key);
    QString makeKey(const QString& filePath, const QString& args) const;
    QVector<Models::LaunchItem> previewLaunchItems() const;

    QLineEdit* nameEdit;
    QLineEdit* descriptionEdit;
    QComboBox* modeCombo;
    QComboBox* dockSideCombo;
    QWidget* dockField;
    QWidget* launcherSection = nullptr;

    class QSlider* opacitySlider = nullptr;
    class QLabel* opacityValueLabel = nullptr;

    class QLabel* entryCountLabel = nullptr;
    class QPushButton* addAppsButton = nullptr;

    class QLabel* selectorCountLabel = nullptr;
    class QLabel* selectorLoadingLabel = nullptr;

    QDialog* selectorDialog = nullptr;
    QLineEdit* discoverySearchEdit = nullptr;
    QListWidget* discoveryList = nullptr;
    QLineEdit* manualInputEdit = nullptr;
    class QPushButton* selectorCancelButton = nullptr;
    class QPushButton* selectorSaveButton = nullptr;
    class QPushButton* browseFileButton = nullptr;
    class QPushButton* browseDirButton = nullptr;

    class QThread* discoveryThread = nullptr;
    bool discoveryLoading = false;
    bool discoveryLoaded = false;

    QVector<Models::LaunchCandidate> discoveryCandidates;
    QVector<Models::LaunchItem> existingItems;
    QVector<Models::LaunchItem> pendingItems;
    QVector<Models::LaunchItem> pendingSnapshot;
    QSet<QString> hiddenCandidateKeys;
    bool hiddenCandidateKeysLoaded = false;

    QTimer* discoveryListFillTimer = nullptr;
    QVector<int> discoveryVisibleCandidateIndices;
    int discoveryVisibleFillCursor = 0;
    QSet<QString> discoveryExistingKeys;
    QSet<QString> discoveryPendingKeys;
    QString discoveryLastQuery;
    bool discoveryListPopulated = false;
    QTimer* discoverySearchDebounceTimer = nullptr;

    QTimer* discoveryIconFillTimer = nullptr;
    QVector<int> discoveryIconRowIndices;
    int discoveryIconFillCursor = 0;
    QHash<QString, QIcon> discoveryIconCache;
};
