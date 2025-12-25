#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QVector>
#include <QStringList>
#include <QCompleter>
#include <QSortFilterProxyModel>
#include <QStringListModel>
#include <QMap>
#include <QSettings>
#include <QProgressDialog>
#include <QCloseEvent>
#include <QLineEdit>
#include "core/database.h"
#include "themes.h"
#include "utils/threads_manager.h"
#include "utils/xml_manager.h"

class QTabWidget;
class QTableWidget;
class QPushButton;
class QComboBox;
class QLabel;
class QCheckBox;
class QMenuBar;
class QMenu;
class QCompleter;
class QStringListModel;
class QAction;

/**
 * @brief Главное окно приложения
 *
 * Управляет пользовательским интерфейсом для работы с выставкой собак.
 * Включает вкладки для собак, владельцев, судей, наград и поиска.
 */

class PrioritizedCompleter :  public QCompleter {
    Q_OBJECT

public:
    explicit PrioritizedCompleter(const QStringList& items, QObject* parent = nullptr);
    void updateCompletions(const QString& prefix);

private:
    QStringList allItems;
    QStringListModel* model;
};

class MainWindow :  public QMainWindow
{
Q_OBJECT

public:
    explicit MainWindow(Database* db, QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void alignCurrentTable();
    // Dogs
    void loadDogs();
    void addDog();
    void editDog();
    void deleteDog();
    void onDogSelectionChanged();
    void onDogDoubleClicked(int row, int column);
    void onFilterAwardsToggled(bool checked);

    // Owners
    void loadOwners();
    void addOwner();
    void editOwner();
    void deleteOwner();
    void viewOwnerDogs();
    void onOwnerDoubleClicked(int row, int column);

    // Judges
    void loadJudges();
    void addJudge();
    void editJudge();
    void deleteJudge();

    // Awards
    void loadAwards();
    void addAward();
    void editAward();
    void deleteAward();

    // Search
    void searchData();

    // Search result interaction
    void onSearchResultDoubleClicked(int row, int column);

    // XML Operations
    void saveToXml();
    void loadFromXml();
    void importFromXml();

    // Reports
    void generatePdfReport();
    void generateHtmlReport();

    // Multithreaded report generation
    void generateMultithreadedReport();
    void onThreadsCompleted();
    void onThreadsFailed(const QString& error);
    void onThreadsProgress(int percent, const QString& stage);

    // Helpers
    void openLogsFolder();

    // Sorting
    void onDogsHeaderClicked(int logicalIndex);
    void onOwnersHeaderClicked(int logicalIndex);
    void onJudgesHeaderClicked(int logicalIndex);
    void onAwardsHeaderClicked(int logicalIndex);

    // Cell click for full text
    void onTableCellClicked(int row, int column);
    void scrollToLastRow(QTableWidget* table);
    void showDogAwardsDialog(const Dog& dog);

    // Theme
    void setLightTheme();
    void setDarkTheme();

    void onOwnerSelectionChanged();
    void onJudgeSelectionChanged();
    void onAwardSelectionChanged();

protected:
    void showEvent(QShowEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private:
    // UI Setup methods
    void setupUI();
    void createMenuBar();
    void refreshAllData();

    // Validation helpers
    bool containsDigits(const QString& text);

    // Report generation
    void generatePdfWithPdfWriter(const QString& fileName);
    QString generateHtmlContent();

    // Table setup
    void setupTable(QTableWidget* table);
    void adjustColumnWidths(QTableWidget* table);

    // Reload table methods
    void reloadDogsTable();
    void reloadOwnersTable();
    void reloadJudgesTable();
    void reloadAwardsTable();

    // Breed autocomplete
    QStringList getBreedsList();
    void updateBreedsCache();

    // Sorting helpers
    enum class SortState { None, Descending, Ascending };
    void sortTable(QTableWidget* table, int column, QMap<int, SortState>& sortStates,
                   const std::function<void()>& reloadFunction);

    // Theme management
    void updateButtonStyles();
    void saveTableState(QTableWidget* table, int& scrollPos, int& selectedRow);
    void restoreTableState(QTableWidget* table, int scrollPos, int selectedRow);
    void applyTheme();
    void saveThemePreference(ThemeType type);
    ThemeType loadThemePreference();
    QString generateStyleSheet(const Theme& theme);
    QColor getAwardColor(int count, int maxCount);
    void updateAwardColors();

    // Styled button creation
    QLineEdit* createLineEditWithCompleter(const QStringList& suggestions,
                                           const QString& placeholder = "",
                                           QWidget* parent = nullptr);  // <-- ДОБАВИТЬ СЮДА
    void showValidationError(const QString& message);
    void showSuccess(const QString& title, const QString& message);
    void handleException(const std:: exception& e, const QString& context);

private:
    enum class ButtonType { Default, Primary, Success, Danger };
    QPushButton* createStyledButton(const QString& text, const QString& iconName = "",
                                    ButtonType type = ButtonType::Default);

    // Core components
    Database* database;
    ThreadsManager* threadsManager;
    XmlManager* xmlManager;
    QProgressDialog* progressDialog;

    // State variables
    bool showOnlyWithAwards;
    Theme currentTheme;
    QString lastGeneratedHtmlPath;
    int lastSearchType; // Track the type of last search performed

    // Breeds cache for autocomplete
    QStringList breedsCache;

    // Sort states for each table
    QMap<int, SortState> dogsSortState;
    QMap<int, SortState> ownersSortState;
    QMap<int, SortState> judgesSortState;
    QMap<int, SortState> awardsSortState;

    // Original data for sorting reset
    std::vector<Dog> originalDogs;
    std::vector<Owner> originalOwners;
    std:: vector<Judge> originalJudges;
    std::vector<Award> originalAwards;

    // UI Components
    QTabWidget *tabWidget;

    // Dogs tab
    QTableWidget *dogsTable;
    QPushButton *addDogBtn;
    QPushButton *editDogBtn;
    QPushButton *deleteDogBtn;
    QPushButton *refreshDogsBtn;
    QCheckBox *filterAwardsCheckbox;

    QPushButton* alignDogsBtn;
    QPushButton* alignOwnersBtn;
    QPushButton* alignJudgesBtn;
    QPushButton* alignAwardsBtn;
    QPushButton* alignSearchBtn;

    // Tab label
    QLabel* tabLabel = nullptr;


    // Owners tab
    QTableWidget *ownersTable;
    QPushButton *addOwnerBtn;
    QPushButton *editOwnerBtn;
    QPushButton *deleteOwnerBtn;
    QPushButton *viewOwnerDogsBtn;
    QPushButton *refreshOwnersBtn;

    QWidget* createAwardsBadge(int count);
    // Judges tab
    QTableWidget *judgesTable;
    QPushButton *addJudgeBtn;
    QPushButton *editJudgeBtn;
    QPushButton *deleteJudgeBtn;
    QPushButton *refreshJudgesBtn;

    // Awards tab
    QTableWidget *awardsTable;
    QPushButton *addAwardBtn;
    QPushButton *editAwardBtn;
    QPushButton *deleteAwardBtn;
    QPushButton *refreshAwardsBtn;

    // Search tab
    QComboBox *searchTypeComboBox;
    QPushButton *searchBtn;
    QTableWidget *searchResultsTable;

    // Helper functions for creating search fields with autocompletion
    struct OwnerSearchResult {
        QLineEdit* lineEdit;
        QMap<QString, int> ownerMap;
    };

    struct DogSearchResult {
        QLineEdit* lineEdit;
        QMap<QString, int> dogMap;
    };

    struct JudgeSearchResult {
        QLineEdit* lineEdit;
        QMap<QString, int> judgeMap;
    };

    OwnerSearchResult createOwnerSearchField(QWidget* parent = nullptr);
    DogSearchResult createDogSearchField(QWidget* parent = nullptr);
    JudgeSearchResult createJudgeSearchField(QWidget* parent = nullptr);

    // Theme menu actions
    QAction *lightThemeAction;
    QAction *darkThemeAction;

};

#endif // MAINWINDOW_H