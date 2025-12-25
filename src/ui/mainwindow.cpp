#include "mainwindow.h"
#include "core/database.h"
#include "core/exceptions.h"
#include "utils/xml_manager.h"
#include "core/validation.h"

#include <QTabWidget>
#include <QScrollArea>
#include <QScrollBar>
#include <QDateTime>
#include <QTimer>
#include <QShowEvent>
#include <QCloseEvent>
#include <QTableWidget>
#include <QPushButton>
#include <QLineEdit>
#include <QComboBox>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QMessageBox>
#include <QHeaderView>
#include <QInputDialog>
#include <QDialog>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QSpinBox>
#include <QTableWidgetItem>
#include <QModelIndex>
#include <QStatusBar>
#include <QDebug>
#include <QRegularExpression>
#include <QFileDialog>
#include <QXmlStreamWriter>
#include <QXmlStreamReader>
#include <QTextDocument>
#include <QPrinter>
#include <QPdfWriter>
#include <QPainter>
#include <QDesktopServices>
#include <QDate>
#include <QDateEdit>
#include <QMenuBar>
#include <QMenu>
#include <QListWidget>
#include <QCheckBox>
#include <QCompleter>
#include <QStringListModel>
#include <QScreen>
#include <QApplication>
#include <QSettings>
#include <QToolTip>
#include <QActionGroup>
#include <QStyle>
#include <QProgressDialog>
#include <QUrl>
#include <QSet>
#include <filesystem>

MainWindow::MainWindow(Database* db, QWidget *parent)
        : QMainWindow(parent),
          database(db),
          showOnlyWithAwards(false),
          threadsManager(nullptr),
          xmlManager(nullptr),
          progressDialog(nullptr),
          lastSearchType(-1)
{
    setWindowTitle("dog Exhibition Management System");
    setMinimumSize(1100, 750);

    // Инициализация менеджеров
    threadsManager = new ThreadsManager(this);
    xmlManager = new XmlManager();

    // Подключение сигналов ThreadsManager
    connect(threadsManager, &ThreadsManager::allThreadsCompleted,
            this, &MainWindow:: onThreadsCompleted);
    connect(threadsManager, &ThreadsManager::threadsFailed,
            this, &MainWindow::onThreadsFailed);
    connect(threadsManager, &ThreadsManager::progressUpdated,
            this, &MainWindow::onThreadsProgress);

    // Загружаем сохранённую тему
    ThemeType savedTheme = loadThemePreference();
    currentTheme = (savedTheme == ThemeType::Dark) ? ThemeManager::darkTheme() : ThemeManager::lightTheme();

    createMenuBar();
    setupUI();
    applyTheme();
    updateBreedsCache();
    refreshAllData();

    LOG_INFO("Main window initialized with {} theme", currentTheme.name. toStdString());
}

MainWindow::~MainWindow()
{
    delete xmlManager;
    LOG_INFO("Closing the main application window");
}

// ==================== THEME MANAGEMENT ====================

void MainWindow::saveThemePreference(ThemeType type) {
    QSettings settings("DogExhibition", "DogExhibitionApp");
    settings.setValue("theme", static_cast<int>(type));
}

ThemeType MainWindow::loadThemePreference() {
    QSettings settings("DogExhibition", "DogExhibitionApp");
    int themeInt = settings.value("theme", static_cast<int>(ThemeType::Light)).toInt();
    return static_cast<ThemeType>(themeInt);
}

void MainWindow::setLightTheme() {
    currentTheme = ThemeManager::lightTheme();
    applyTheme();
    saveThemePreference(ThemeType::Light);
    lightThemeAction->setChecked(true);
    updateAwardColors();
    updateButtonStyles();
    LOG_INFO("Switched to Light theme");
}

void MainWindow::setDarkTheme() {
    currentTheme = ThemeManager::darkTheme();
    applyTheme();
    saveThemePreference(ThemeType::Dark);
    darkThemeAction->setChecked(true);
    updateAwardColors();
    updateButtonStyles();
    LOG_INFO("Switched to Dark theme");
}

QColor MainWindow::getAwardColor(int count, int maxCount) {
    if (count == 0) {
        return currentTheme.awardsZero;
    }
    if (maxCount <= 1) {
        return currentTheme.awardsMax;
    }

    // Градиент от жёлтого к зелёному
    double ratio = static_cast<double>(count - 1) / static_cast<double>(maxCount - 1);

    int r = static_cast<int>(currentTheme.awardsMin.red() + ratio * (currentTheme.awardsMax. red() - currentTheme.awardsMin.red()));
    int g = static_cast<int>(currentTheme.awardsMin.green() + ratio * (currentTheme.awardsMax.green() - currentTheme.awardsMin.green()));
    int b = static_cast<int>(currentTheme.awardsMin.blue() + ratio * (currentTheme.awardsMax.blue() - currentTheme.awardsMin.blue()));

    return QColor(r, g, b);
}

void MainWindow::updateAwardColors() {
    // Находим максимальное количество наград
    int maxAwards = 0;
    for (const auto& dog : originalDogs) {
        maxAwards = std::max(maxAwards, static_cast<int>(dog.awards.size()));
    }

    // Обновляем цвета в таблице собак
    for (int row = 0; row < dogsTable->rowCount(); ++row) {
        QTableWidgetItem* awardsItem = dogsTable->item(row, 4);
        if (awardsItem) {
            int count = awardsItem->data(Qt::DisplayRole).toInt();
            QColor color = getAwardColor(count, maxAwards);
            awardsItem->setForeground(color);
            awardsItem->setFont(QFont(awardsItem->font().family(), -1, QFont:: Bold));
        }
    }
}

QString MainWindow::generateStyleSheet(const Theme& theme) {
    return QString(R"(
        /* Main Window */
        QMainWindow {
            background-color: %1;
        }

        /* Central Widget */
        QWidget {
            background-color: %1;
            color:  %2;
        }

        /* Tab Widget */
        QTabWidget:: pane {
            border:  1px solid %3;
            border-radius: 8px;
            background-color: %1;
            margin-top: -1px;
        }

        QTabBar::tab {
            background-color: %4;
            color: %5;
            padding: 10px 20px;
            margin-right: 4px;
            border-top-left-radius: 8px;
            border-top-right-radius: 8px;
            border: 1px solid %3;
            border-bottom:  none;
        }

        QTabBar::tab:selected {
            background-color: %1;
            color:  %2;
            font-weight: bold;
        }

        QTabBar::tab:hover: ! selected {
            background-color: %6;
        }

        /* Tables */
        QTableWidget {
            background-color: %7;
            alternate-background-color:  %8;
            gridline-color: %9;
            border: 1px solid %3;
            border-radius:  8px;
            selection-background-color:  %10;
        }

        QTableWidget::item {
            padding: 8px;
            border-bottom: 1px solid %9;
        }

        QTableWidget::item:selected {
            background-color: %10;
            color: %2;
        }

        QHeaderView:: section {
            background-color: %11;
            color: %12;
            padding: 12px 8px;
            border:  none;
            border-bottom: 2px solid %9;
            font-weight: 600;
            text-transform: uppercase;
            font-size: 11px;
        }

        QHeaderView::section: first {
            border-top-left-radius:  8px;
        }

        QHeaderView::section:last {
            border-top-right-radius: 8px;
        }

        QHeaderView::section:hover {
            background-color: %6;
        }

        /* Scrollbars */
        QScrollBar: vertical {
            background-color: %4;
            width: 12px;
            border-radius: 6px;
            margin: 0;
        }

        QScrollBar:: handle:vertical {
            background-color:  %5;
            border-radius: 6px;
            min-height: 30px;
        }

        QScrollBar::handle: vertical:hover {
            background-color:  %13;
        }

        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0;
        }

        QScrollBar: horizontal {
            background-color: %4;
            height:  12px;
            border-radius:  6px;
        }

        QScrollBar::handle:horizontal {
            background-color: %5;
            border-radius: 6px;
            min-width: 30px;
        }

        /* Push Buttons */
        QPushButton {
            background-color: %14;
            color:  %15;
            border: 1px solid %3;
            border-radius:  6px;
            padding: 8px 16px;
            font-weight: 500;
            min-width: 80px;
        }

        QPushButton:hover {
            background-color: %16;
            border-color: %17;
        }

        QPushButton:pressed {
            background-color:  %17;
        }

        QPushButton:disabled {
            background-color: %4;
            color:  %5;
        }

        QPushButton#primaryButton {
            background-color: %18;
            color:  %19;
            border:  none;
        }

        QPushButton#primaryButton:hover {
            background-color:  %20;
        }

        QPushButton#dangerButton {
            background-color: %21;
            color: #DC2626;
            border: 1px solid #FECACA;
        }

        QPushButton#dangerButton:hover {
            background-color: %22;
        }

        /* ComboBox */
        QComboBox {
            background-color: %1;
            color:  %2;
            border: 1px solid %3;
            border-radius:  6px;
            padding: 8px 12px;
            min-width: 150px;
        }

        QComboBox: hover {
            border-color: %17;
        }

        QComboBox::drop-down {
            border:  none;
            width: 30px;
        }

        QComboBox:: down-arrow {
            width: 12px;
            height: 12px;
        }

        QComboBox QAbstractItemView {
            background-color: %1;
            color: %2;
            border:  1px solid %3;
            border-radius: 6px;
            selection-background-color:  %10;
        }

        /* Line Edit */
        QLineEdit {
            background-color: %1;
            color: %2;
            border: 1px solid %3;
            border-radius: 6px;
            padding: 8px 12px;
        }

        QLineEdit:focus {
            border-color: %18;
        }

        /* CheckBox */
        QCheckBox {
            color: %2;
            spacing: 8px;
        }

        QCheckBox::indicator {
            width: 18px;
            height: 18px;
            border: 2px solid %3;
            border-radius: 4px;
            background-color: %1;
        }

        QCheckBox::indicator:checked {
            background-color: %18;
            border-color: %18;
        }

        /* Group Box */
        QGroupBox {
            font-weight: bold;
            border: 1px solid %3;
            border-radius: 8px;
            margin-top: 12px;
            padding-top: 12px;
        }

        QGroupBox::title {
            subcontrol-origin: margin;
            left: 12px;
            padding: 0 8px;
        }

        /* Menu Bar */
        QMenuBar {
            background-color: %4;
            color:  %2;
            border-bottom: 1px solid %3;
            padding:  4px;
        }

        QMenuBar::item {
            padding: 6px 12px;
            border-radius: 4px;
        }

        QMenuBar::item:hover {
            background-color: %6;
        }

        QMenuBar::item:selected {
            background-color: %6;
        }

        QMenu {
            background-color: %1;
            color: %2;
            border: 1px solid %3;
            border-radius: 8px;
            padding: 8px;
        }

        QMenu:: item {
            padding: 8px 24px;
            border-radius: 4px;
        }

        QMenu::item:selected {
            background-color: %10;
        }

        QMenu:: separator {
            height: 1px;
            background-color: %3;
            margin: 4px 8px;
        }

        /* Status Bar */
        QStatusBar {
            background-color: %4;
            color:  %5;
            border-top: 1px solid %3;
        }

        /* Tool Tip */
        QToolTip {
            background-color:  %1;
            color: %2;
            border: 1px solid %3;
            border-radius: 6px;
            padding:  8px;
        }

        /* Date Edit */
        QDateEdit {
            background-color: %1;
            color:  %2;
            border: 1px solid %3;
            border-radius:  6px;
            padding: 8px;
        }

        QDateEdit::drop-down {
            border: none;
            width: 30px;
        }

        /* List Widget */
        QListWidget {
            background-color: %1;
            color: %2;
            border: 1px solid %3;
            border-radius: 6px;
        }

        QListWidget::item {
            padding:  6px;
            border-radius: 4px;
        }

        QListWidget::item:selected {
            background-color: %10;
        }

        /* Dialog */
        QDialog {
            background-color: %1;
        }

        /* Labels */
        QLabel {
            color:  %2;
        }
    )")
            . arg(theme.background. name())           // %1
            .arg(theme.foreground.name())           // %2
            .arg(theme. border.name())               // %3
            . arg(theme.backgroundAlt.name())        // %4
            . arg(theme.foregroundMuted.name())      // %5
            .arg(theme. tableRowAlt.name())          // %6
            .arg(theme.tableBackground.name())      // %7
            .arg(theme. tableRowAlt.name())          // %8
            .arg(theme. tableBorder.name())          // %9
            .arg(theme.tableSelection. name())       // %10
            .arg(theme. tableHeader.name())          // %11
            . arg(theme.tableHeaderText.name())      // %12
            .arg(theme.buttonSecondaryHover.name()) // %13
            .arg(theme. buttonSecondary. name())      // %14
            .arg(theme. buttonSecondaryText.name())  // %15
            . arg(theme.buttonSecondaryHover.name()) // %16
            .arg(theme. buttonPrimary.name())        // %17
            .arg(theme. buttonPrimary.name())        // %18
            . arg(theme.buttonPrimaryText.name())    // %19
            . arg(theme.buttonPrimaryHover. name())   // %20
            .arg(theme. buttonDanger.name())         // %21
            .arg(theme. buttonDangerHover.name());   // %22
}

void MainWindow::applyTheme() {
    QString styleSheet;

    if (currentTheme.type == ThemeType::Dark) {
        styleSheet = R"(
            QMainWindow, QDialog {
                background-color: #1e1e1e;
                color: #d4d4d4;
            }

            QWidget {
                background-color: #1e1e1e;
                color: #d4d4d4;
            }

            QTabWidget:: pane {
                border: 1px solid #3d3d3d;
                background-color: #252526;
                border-radius: 4px;
            }

            QTabBar::tab {
                background-color: #2d2d2d;
                color: #d4d4d4;
                padding: 8px 16px;
                margin-right: 2px;
                border-top-left-radius: 4px;
                border-top-right-radius: 4px;
            }

            QTabBar::tab: selected {
                background-color: #0078d4;
                color: #ffffff;
            }

            QTabBar::tab:hover: ! selected {
                background-color: #3d3d3d;
            }

            QTableWidget {
                background-color: #252526;
                alternate-background-color:  #2d2d2d;
                color: #d4d4d4;
                gridline-color: #3d3d3d;
                border:  1px solid #3d3d3d;
                border-radius: 4px;
                selection-background-color:  #0078d4;
                selection-color: #ffffff;
            }

            QTableWidget::item: hover {
                background-color: #333333;
            }

            QHeaderView:: section {
                background-color: #2d2d2d;
                color: #d4d4d4;
                padding: 8px;
                border:  none;
                border-bottom: 2px solid #0078d4;
                font-weight: bold;
            }

            QHeaderView::section:hover {
                background-color: #3d3d3d;
            }

            QLineEdit, QComboBox, QSpinBox, QDateEdit {
                background-color: #3c3c3c;
                color: #d4d4d4;
                border: 1px solid #555555;
                border-radius:  4px;
                padding: 6px;
                selection-background-color:  #0078d4;
            }

            QLineEdit:focus, QComboBox: focus, QSpinBox:focus, QDateEdit:focus {
                border-color: #0078d4;
            }

            QComboBox::drop-down {
                border:  none;
                width: 20px;
            }

            QComboBox QAbstractItemView {
                background-color: #2d2d2d;
                color:  #d4d4d4;
                border: 1px solid #555555;
                selection-background-color:  #0078d4;
            }

            QGroupBox {
                color: #d4d4d4;
                border: 1px solid #3d3d3d;
                border-radius: 4px;
                margin-top: 12px;
                padding-top: 8px;
            }

            QGroupBox::title {
                subcontrol-origin: margin;
                left: 10px;
                padding: 0 5px;
            }

            QScrollBar:vertical {
                background-color: #2d2d2d;
                width: 12px;
                border-radius: 6px;
            }

            QScrollBar:: handle:vertical {
                background-color:  #555555;
                min-height: 30px;
                border-radius: 6px;
            }

            QScrollBar::handle:vertical:hover {
                background-color: #666666;
            }

            QScrollBar: horizontal {
                background-color: #2d2d2d;
                height:  12px;
                border-radius:  6px;
            }

            QScrollBar:: handle:horizontal {
                background-color:  #555555;
                min-width:  30px;
                border-radius:  6px;
            }

            QScrollBar:: add-line, QScrollBar::sub-line {
                width: 0;
                height: 0;
            }

            QMenuBar {
                background-color: #2d2d2d;
                color:  #d4d4d4;
                border-bottom: 1px solid #3d3d3d;
                padding:  2px;
            }

            QMenuBar::item {
                background-color: transparent;
                padding:  6px 12px;
                border-radius: 4px;
            }

            QMenuBar::item:hover {
                background-color: #3d3d3d;
            }

            QMenuBar::item:selected {
                background-color: #3d3d3d;
            }

            QMenuBar::item:pressed {
                background-color: #0078d4;
            }

            QMenu {
                background-color: #2d2d2d;
                color:  #d4d4d4;
                border: 1px solid #3d3d3d;
                border-radius:  4px;
                padding: 4px;
            }

            QMenu::item {
                padding: 8px 24px;
                border-radius: 4px;
                background-color: transparent;
            }

            QMenu::item:hover {
                background-color: #3d3d3d;
            }

            QMenu::item:selected {
                background-color: #0078d4;
                color: #ffffff;
            }

            QMenu::item:pressed {
                background-color: #005a9e;
            }

            QMenu:: separator {
                height: 1px;
                background-color: #3d3d3d;
                margin: 4px 8px;
            }

            QStatusBar {
                background-color: #2d2d2d;
                color:  #d4d4d4;
                border-top: 1px solid #3d3d3d;
            }

            QMessageBox {
                background-color: #2d2d2d;
                color:  #d4d4d4;
            }

            QCheckBox {
                color: #d4d4d4;
                spacing: 8px;
            }

            QCheckBox::indicator {
                width: 18px;
                height: 18px;
                border:  2px solid #555555;
                border-radius: 4px;
                background-color: #3c3c3c;
            }

            QCheckBox::indicator:checked {
                background-color: #0078d4;
                border-color: #0078d4;
            }

            QCheckBox:: indicator:hover {
                border-color: #0078d4;
            }

            QListWidget {
                background-color: #2d2d2d;
                color:  #d4d4d4;
                border: 1px solid #3d3d3d;
                border-radius: 4px;
            }

            QListWidget::item {
                padding: 4px;
            }

            QListWidget::item:hover {
                background-color: #3d3d3d;
            }

            QListWidget::item: selected {
                background-color: #0078d4;
                color: #ffffff;
            }

            QLabel {
                color:  #d4d4d4;
            }

            QToolTip {
                background-color: #3d3d3d;
                color:  #d4d4d4;
                border: 1px solid #555555;
                border-radius: 4px;
                padding: 4px;
            }
        )";
    } else {
        // Светлая тема - более мягкие цвета
        styleSheet = R"(
            QMainWindow, QDialog {
                background-color:  #f5f5f5;
                color:  #333333;
            }

            QWidget {
                background-color:  #f5f5f5;
                color: #333333;
            }

            QTabWidget::pane {
                border: 1px solid #d0d0d0;
                background-color: #fafafa;
                border-radius: 4px;
            }

            QTabBar::tab {
                background-color: #e8e8e8;
                color: #333333;
                padding: 8px 16px;
                margin-right:  2px;
                border-top-left-radius: 4px;
                border-top-right-radius: 4px;
            }

            QTabBar::tab: selected {
                background-color: #0078d4;
                color: #ffffff;
            }

            QTabBar::tab:hover:!selected {
                background-color:  #d8d8d8;
            }

            QTableWidget {
                background-color: #fafafa;
                alternate-background-color:  #f0f0f0;
                color: #333333;
                gridline-color:  #d0d0d0;
                border: 1px solid #d0d0d0;
                border-radius:  4px;
                selection-background-color: #0078d4;
                selection-color: #ffffff;
            }

            QTableWidget::item: hover {
                background-color: #e8f4fc;
            }

            QHeaderView::section {
                background-color: #e8e8e8;
                color: #333333;
                padding: 8px;
                border:  none;
                border-bottom: 2px solid #0078d4;
                font-weight: bold;
            }

            QHeaderView::section:hover {
                background-color: #d8d8d8;
            }

            QLineEdit, QComboBox, QSpinBox, QDateEdit {
                background-color: #ffffff;
                color:  #333333;
                border: 1px solid #c0c0c0;
                border-radius: 4px;
                padding:  6px;
                selection-background-color: #0078d4;
            }

            QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDateEdit:focus {
                border-color: #0078d4;
            }

            QComboBox:: drop-down {
                border: none;
                width: 20px;
            }

            QComboBox QAbstractItemView {
                background-color: #ffffff;
                color:  #333333;
                border: 1px solid #c0c0c0;
                selection-background-color:  #0078d4;
            }

            QGroupBox {
                color: #333333;
                border: 1px solid #d0d0d0;
                border-radius: 4px;
                margin-top: 12px;
                padding-top: 8px;
            }

            QGroupBox::title {
                subcontrol-origin: margin;
                left: 10px;
                padding: 0 5px;
            }

            QScrollBar:vertical {
                background-color: #f0f0f0;
                width: 12px;
                border-radius: 6px;
            }

            QScrollBar::handle:vertical {
                background-color: #c0c0c0;
                min-height: 30px;
                border-radius: 6px;
            }

            QScrollBar::handle:vertical:hover {
                background-color: #a0a0a0;
            }

            QScrollBar: horizontal {
                background-color: #f0f0f0;
                height:  12px;
                border-radius:  6px;
            }

            QScrollBar:: handle:horizontal {
                background-color:  #c0c0c0;
                min-width: 30px;
                border-radius: 6px;
            }

            QScrollBar::add-line, QScrollBar::sub-line {
                width:  0;
                height: 0;
            }

            QMenuBar {
                background-color: #e8e8e8;
                color: #333333;
                border-bottom: 1px solid #d0d0d0;
                padding:  2px;
            }

            QMenuBar:: item {
                background-color: transparent;
                padding: 6px 12px;
                border-radius: 4px;
            }

            QMenuBar::item:hover {
                background-color: #d0d0d0;
            }

            QMenuBar::item:selected {
                background-color: #d0d0d0;
            }

            QMenuBar::item:pressed {
                background-color: #0078d4;
                color: #ffffff;
            }

            QMenu {
                background-color: #ffffff;
                color:  #333333;
                border: 1px solid #d0d0d0;
                border-radius: 4px;
                padding:  4px;
            }

            QMenu::item {
                padding:  8px 24px;
                border-radius: 4px;
                background-color: transparent;
            }

            QMenu::item:hover {
                background-color: #e8f4fc;
            }

            QMenu::item:selected {
                background-color: #0078d4;
                color: #ffffff;
            }

            QMenu::item:pressed {
                background-color: #005a9e;
            }

            QMenu:: separator {
                height: 1px;
                background-color: #d0d0d0;
                margin: 4px 8px;
            }

            QStatusBar {
                background-color: #e8e8e8;
                color: #333333;
                border-top: 1px solid #d0d0d0;
            }

            QMessageBox {
                background-color: #f5f5f5;
                color:  #333333;
            }

            QCheckBox {
                color: #333333;
                spacing: 8px;
            }

            QCheckBox::indicator {
                width: 18px;
                height: 18px;
                border: 2px solid #c0c0c0;
                border-radius: 4px;
                background-color: #ffffff;
            }

            QCheckBox::indicator:checked {
                background-color: #0078d4;
                border-color: #0078d4;
            }

            QCheckBox:: indicator:hover {
                border-color:  #0078d4;
            }

            QListWidget {
                background-color: #ffffff;
                color:  #333333;
                border: 1px solid #d0d0d0;
                border-radius: 4px;
            }

            QListWidget::item {
                padding: 4px;
            }

            QListWidget::item:hover {
                background-color: #e8f4fc;
            }

            QListWidget::item:selected {
                background-color: #0078d4;
                color: #ffffff;
            }

            QLabel {
                color: #333333;
                background-color: transparent;
            }

            QToolTip {
                background-color: #ffffff;
                color: #333333;
                border: 1px solid #c0c0c0;
                border-radius: 4px;
                padding:  4px;
            }
        )";
    }

    setStyleSheet(styleSheet);

    // Обновляем стили кнопок после смены темы
    updateButtonStyles();
}

QPushButton* MainWindow::createStyledButton(const QString& text, const QString& iconName,
                                            ButtonType type) {
    QPushButton* btn = new QPushButton(text);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setMinimumHeight(32);
    btn->setMinimumWidth(80);

    QString bgColor, hoverColor, pressedColor, textColor, borderColor, disabledBgColor, disabledTextColor;
    bool isDark = (currentTheme.type == ThemeType::Dark);

    switch (type) {
        case ButtonType::Primary:  // Edit кнопка - ФИОЛЕТОВАЯ
            bgColor = "#8b5cf6";
            hoverColor = "#7c3aed";
            pressedColor = "#6d28d9";
            textColor = "#ffffff";
            borderColor = "#8b5cf6";
            disabledBgColor = "#4c1d95";
            disabledTextColor = "#a78bfa";
            break;
        case ButtonType::Success:  // Add кнопка - ЗЕЛЕНАЯ
            bgColor = "#22c55e";
            hoverColor = "#16a34a";
            pressedColor = "#15803d";
            textColor = "#ffffff";
            borderColor = "#22c55e";
            disabledBgColor = isDark ? "#2a2a2a" : "#e8e8e8";
            disabledTextColor = isDark ? "#666666" : "#999999";
            break;
        case ButtonType::Danger:  // Delete кнопка - КРАСНАЯ
            bgColor = "#ef4444";
            hoverColor = "#dc2626";
            pressedColor = "#b91c1c";
            textColor = "#ffffff";
            borderColor = "#ef4444";
            disabledBgColor = "#7f1d1d";
            disabledTextColor = "#fca5a5";
            break;
        default:  // Default - для остальных кнопок
            bgColor = isDark ? "#3d3d3d" : "#f0f0f0";
            hoverColor = isDark ? "#4d4d4d" : "#e0e0e0";
            pressedColor = isDark ? "#2d2d2d" : "#d0d0d0";
            textColor = isDark ? "#ffffff" : "#333333";
            borderColor = isDark ? "#555555" : "#c0c0c0";
            disabledBgColor = isDark ? "#2a2a2a" : "#e8e8e8";
            disabledTextColor = isDark ? "#666666" : "#999999";
            break;
    }

    QString buttonStyle = QString(
            "QPushButton {"
            "   background-color: %1;"
            "   color: %2;"
            "   border: 1px solid %3;"
            "   border-radius: 4px;"
            "   padding: 6px 12px;"
            "   font-weight: 500;"
            "}"
            "QPushButton:hover {"
            "   background-color: %4;"
            "}"
            "QPushButton:pressed {"
            "   background-color: %5;"
            "}"
            "QPushButton:disabled {"
            "   background-color: %6;"
            "   color: %7;"
            "   border-color: %6;"
            "}"
    ).arg(bgColor, textColor, borderColor, hoverColor, pressedColor,
          disabledBgColor, disabledTextColor);

    btn->setStyleSheet(buttonStyle);

    if (!iconName.isEmpty()) {
        QStyle* style = QApplication::style();
        QIcon icon;

        if (iconName == "add") {
            icon = style->standardIcon(QStyle::SP_FileDialogNewFolder);
        } else if (iconName == "edit") {
            icon = style->standardIcon(QStyle::SP_FileDialogDetailedView);
        } else if (iconName == "delete") {
            icon = style->standardIcon(QStyle::SP_TrashIcon);
        } else if (iconName == "refresh") {
            icon = style->standardIcon(QStyle::SP_BrowserReload);
        } else if (iconName == "save") {
            icon = style->standardIcon(QStyle::SP_DialogSaveButton);
        } else if (iconName == "open") {
            icon = style->standardIcon(QStyle::SP_DialogOpenButton);
        } else if (iconName == "pdf") {
            icon = style->standardIcon(QStyle::SP_FileIcon);
        } else if (iconName == "folder") {
            icon = style->standardIcon(QStyle::SP_DirIcon);
        } else if (iconName == "search") {
            icon = style->standardIcon(QStyle::SP_FileDialogContentsView);
        } else if (iconName == "view") {
            icon = style->standardIcon(QStyle::SP_FileDialogInfoView);
        } else if (iconName == "align") {
            icon = style->standardIcon(QStyle::SP_FileDialogListView);
        }

        if (!icon.isNull()) {
            btn->setIcon(icon);
            btn->setIconSize(QSize(16, 16));
        }
    }

    return btn;
}

void MainWindow::setupTable(QTableWidget* table) {
    table->setEditTriggers(QAbstractItemView:: NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setAlternatingRowColors(true);
    table->setShowGrid(true);
    table->setMouseTracking(true);
    table->verticalHeader()->setVisible(false);

    // Interactive режим - пользователь может менять ширину
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    table->horizontalHeader()->setStretchLastSection(true);
    table->horizontalHeader()->setSectionsClickable(true);
    table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    // Показываем полный текст при клике на обрезанную ячейку
    connect(table, &QTableWidget::cellClicked, this, [table](int row, int col) {
        QTableWidgetItem* item = table->item(row, col);
        if (item) {
            QString fullText = item->text();
            QFontMetrics fm(item->font());
            int columnWidth = table->columnWidth(col);

            if (fm.horizontalAdvance(fullText) > columnWidth - 10) {
                QToolTip::showText(QCursor::pos(), fullText, table);
            }
        }
    });
}

void MainWindow::onTableCellClicked(int row, int column) {
    Q_UNUSED(row);
    Q_UNUSED(column);
    // Можно добавить логику выбора ячейки, если нужно
}

void MainWindow::adjustColumnWidths(QTableWidget* table) {
    if (!table || table->columnCount() == 0) return;

    int tableWidth = table->viewport()->width();
    if (tableWidth <= 0) {
        tableWidth = table->width() - 30; // Примерная ширина если viewport ещё не готов
    }

    int columnCount = table->columnCount();
    int columnWidth = tableWidth / columnCount;

    // Устанавливаем равную ширину для всех столбцов
    for (int i = 0; i < columnCount; ++i) {
        table->setColumnWidth(i, columnWidth);
    }
}

QStringList MainWindow::getBreedsList() {
    return breedsCache;
}

void MainWindow::updateBreedsCache() {
    breedsCache. clear();
    try {
        auto breeds = database->getAllBreeds();
        for (const auto& breed : breeds) {
            breedsCache << QString::fromStdString(breed);
        }
    } catch (...) {
        LOG_WARN("Failed to update breeds cache");
    }
}

void MainWindow::setupUI() {
    QWidget *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);
    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->setSpacing(12);

    // ==================== TAB WIDGET ====================
    tabWidget = new QTabWidget(this);
    tabWidget->setDocumentMode(true);

    // Отображение текущей вкладки в статус-баре
    connect(tabWidget, &QTabWidget:: currentChanged, this, [this](int index) {
        QStringList tabNames = {"Dogs", "Owners", "Judges", "Awards", "Search"};
        if (index >= 0 && index < tabNames.size()) {
            QString tabInfo = QString("Current tab: %1").arg(tabNames[index]);

            // Добавляем постоянную метку в статус-бар
            if (! tabLabel) {
                tabLabel = new QLabel();
                statusBar()->addPermanentWidget(tabLabel);
            }
            tabLabel->setText(tabInfo);
        }
    });

    // ==================== DOGS TAB ====================
    QWidget *dogsTab = new QWidget();
    QVBoxLayout *dogsLayout = new QVBoxLayout(dogsTab);
    dogsLayout->setContentsMargins(16, 16, 16, 16);
    dogsLayout->setSpacing(12);

    QHBoxLayout *dogsButtonLayout = new QHBoxLayout();
    dogsButtonLayout->setSpacing(8);

    addDogBtn = createStyledButton("Add dog", "add", ButtonType::Success);
    editDogBtn = createStyledButton("Edit", "edit", ButtonType::Primary);
    deleteDogBtn = createStyledButton("Delete", "delete", ButtonType::Danger);
    refreshDogsBtn = createStyledButton("Refresh", "refresh");
    alignDogsBtn = createStyledButton("Align", "align");
    filterAwardsCheckbox = new QCheckBox("Show only dogs with awards");

    dogsButtonLayout->addWidget(addDogBtn);
    dogsButtonLayout->addWidget(editDogBtn);
    dogsButtonLayout->addWidget(deleteDogBtn);
    dogsButtonLayout->addSpacing(16);
    dogsButtonLayout->addWidget(refreshDogsBtn);
    dogsButtonLayout->addWidget(alignDogsBtn);
    dogsButtonLayout->addStretch();
    dogsButtonLayout->addWidget(filterAwardsCheckbox);

    dogsTable = new QTableWidget();
    dogsTable->setColumnCount(5);
    dogsTable->setHorizontalHeaderLabels({"ID", "Name", "Breed", "owner", "Awards"});
    setupTable(dogsTable);

    dogsLayout->addLayout(dogsButtonLayout);
    dogsLayout->addWidget(dogsTable);

    // ==================== OWNERS TAB ====================
    QWidget *ownersTab = new QWidget();
    QVBoxLayout *ownersLayout = new QVBoxLayout(ownersTab);
    ownersLayout->setContentsMargins(16, 16, 16, 16);
    ownersLayout->setSpacing(12);

    QHBoxLayout *ownersButtonLayout = new QHBoxLayout();
    ownersButtonLayout->setSpacing(8);

    addOwnerBtn = createStyledButton("Add owner", "add", ButtonType::Success);
    editOwnerBtn = createStyledButton("Edit", "edit", ButtonType::Primary);
    deleteOwnerBtn = createStyledButton("Delete", "delete", ButtonType::Danger);
    viewOwnerDogsBtn = createStyledButton("View Dogs", "view");
    refreshOwnersBtn = createStyledButton("Refresh", "refresh");
    alignOwnersBtn = createStyledButton("Align", "align");

    ownersButtonLayout->addWidget(addOwnerBtn);
    ownersButtonLayout->addWidget(editOwnerBtn);
    ownersButtonLayout->addWidget(deleteOwnerBtn);
    ownersButtonLayout->addSpacing(16);
    ownersButtonLayout->addWidget(viewOwnerDogsBtn);
    ownersButtonLayout->addWidget(refreshOwnersBtn);
    ownersButtonLayout->addWidget(alignOwnersBtn);
    ownersButtonLayout->addStretch();

    ownersTable = new QTableWidget();
    ownersTable->setColumnCount(5);
    ownersTable->setHorizontalHeaderLabels({"ID", "First Name", "Last Name", "Phone", "Address"});
    setupTable(ownersTable);

    ownersLayout->addLayout(ownersButtonLayout);
    ownersLayout->addWidget(ownersTable);

    // ==================== JUDGES TAB ====================
    QWidget *judgesTab = new QWidget();
    QVBoxLayout *judgesLayout = new QVBoxLayout(judgesTab);
    judgesLayout->setContentsMargins(16, 16, 16, 16);
    judgesLayout->setSpacing(12);

    QHBoxLayout *judgesButtonLayout = new QHBoxLayout();
    judgesButtonLayout->setSpacing(8);

    addJudgeBtn = createStyledButton("Add judge", "add", ButtonType::Success);
    editJudgeBtn = createStyledButton("Edit", "edit", ButtonType:: Primary);
    deleteJudgeBtn = createStyledButton("Delete", "delete", ButtonType::Danger);
    refreshJudgesBtn = createStyledButton("Refresh", "refresh");
    alignJudgesBtn = createStyledButton("Align", "align");

    judgesButtonLayout->addWidget(addJudgeBtn);
    judgesButtonLayout->addWidget(editJudgeBtn);
    judgesButtonLayout->addWidget(deleteJudgeBtn);
    judgesButtonLayout->addSpacing(16);
    judgesButtonLayout->addWidget(refreshJudgesBtn);
    judgesButtonLayout->addWidget(alignJudgesBtn);
    judgesButtonLayout->addStretch();

    judgesTable = new QTableWidget();
    judgesTable->setColumnCount(5);
    judgesTable->setHorizontalHeaderLabels({"ID", "First Name", "Last Name", "Phone", "Specializations"});
    setupTable(judgesTable);

    judgesLayout->addLayout(judgesButtonLayout);
    judgesLayout->addWidget(judgesTable);

    // ==================== AWARDS TAB ====================
    QWidget *awardsTab = new QWidget();
    QVBoxLayout *awardsLayout = new QVBoxLayout(awardsTab);
    awardsLayout->setContentsMargins(16, 16, 16, 16);
    awardsLayout->setSpacing(12);

    QHBoxLayout *awardsButtonLayout = new QHBoxLayout();
    awardsButtonLayout->setSpacing(8);

    addAwardBtn = createStyledButton("Add award", "add", ButtonType::Success);
    editAwardBtn = createStyledButton("Edit", "edit", ButtonType::Primary);
    deleteAwardBtn = createStyledButton("Delete", "delete", ButtonType:: Danger);
    refreshAwardsBtn = createStyledButton("Refresh", "refresh");
    alignAwardsBtn = createStyledButton("Align", "align");

    awardsButtonLayout->addWidget(addAwardBtn);
    awardsButtonLayout->addWidget(editAwardBtn);
    awardsButtonLayout->addWidget(deleteAwardBtn);
    awardsButtonLayout->addSpacing(16);
    awardsButtonLayout->addWidget(refreshAwardsBtn);
    awardsButtonLayout->addWidget(alignAwardsBtn);
    awardsButtonLayout->addStretch();

    awardsTable = new QTableWidget();
    awardsTable->setColumnCount(6);
    awardsTable->setHorizontalHeaderLabels({"ID", "award Name", "Date", "dog", "Breed", "judge"});
    setupTable(awardsTable);

    awardsLayout->addLayout(awardsButtonLayout);
    awardsLayout->addWidget(awardsTable);

    // ==================== SEARCH TAB ====================
    QWidget *searchTab = new QWidget();
    QVBoxLayout *searchLayout = new QVBoxLayout(searchTab);
    searchLayout->setContentsMargins(16, 16, 16, 16);
    searchLayout->setSpacing(12);

    QHBoxLayout *searchControlsLayout = new QHBoxLayout();
    searchControlsLayout->setSpacing(12);

    QLabel *searchLabel = new QLabel("Search type:");
    searchTypeComboBox = new QComboBox();
    searchTypeComboBox->addItems({
                                         "Dogs by breed",
                                         "Dogs by owner",
                                         "Judges by specialization",
                                         "Judges by name",
                                         "Dogs with awards",
                                         "Owners by dog breed"
                                 });
    searchTypeComboBox->setMinimumWidth(200);

    searchBtn = createStyledButton("Search", "search", ButtonType::Primary);
    alignSearchBtn = createStyledButton("Align", "align");

    searchControlsLayout->addWidget(searchLabel);
    searchControlsLayout->addWidget(searchTypeComboBox);
    searchControlsLayout->addWidget(searchBtn);
    searchControlsLayout->addWidget(alignSearchBtn);
    searchControlsLayout->addStretch();

    searchResultsTable = new QTableWidget();
    setupTable(searchResultsTable);

    searchLayout->addLayout(searchControlsLayout);
    searchLayout->addWidget(searchResultsTable);

    // ==================== ADD TABS ====================
    tabWidget->addTab(dogsTab, "  Dogs  ");
    tabWidget->addTab(ownersTab, "  Owners  ");
    tabWidget->addTab(judgesTab, "  Judges  ");
    tabWidget->addTab(awardsTab, "  Awards  ");
    tabWidget->addTab(searchTab, "  Search  ");

    mainLayout->addWidget(tabWidget);

    // Initial states
    editOwnerBtn->setEnabled(false);
    deleteOwnerBtn->setEnabled(false);
    editJudgeBtn->setEnabled(false);
    deleteJudgeBtn->setEnabled(false);
    editAwardBtn->setEnabled(false);
    deleteAwardBtn->setEnabled(false);

    // ==================== CONNECTIONS ====================
    // Dogs
    connect(addDogBtn, &QPushButton::clicked, this, &MainWindow::addDog);
    connect(editDogBtn, &QPushButton::clicked, this, &MainWindow:: editDog);
    connect(deleteDogBtn, &QPushButton::clicked, this, &MainWindow::deleteDog);
    connect(refreshDogsBtn, &QPushButton::clicked, this, &MainWindow::loadDogs);
    connect(alignDogsBtn, &QPushButton::clicked, this, [this]() {
        adjustColumnWidths(dogsTable);
        statusBar()->showMessage("Dogs table aligned", 2000);
    });
    connect(filterAwardsCheckbox, &QCheckBox:: toggled, this, &MainWindow::onFilterAwardsToggled);
    connect(dogsTable, &QTableWidget:: itemSelectionChanged, this, &MainWindow::onDogSelectionChanged);
    connect(dogsTable, &QTableWidget::cellDoubleClicked, this, &MainWindow::onDogDoubleClicked);
    connect(dogsTable->horizontalHeader(), &QHeaderView::sectionClicked, this, &MainWindow::onDogsHeaderClicked);

    // Owners
    connect(addOwnerBtn, &QPushButton:: clicked, this, &MainWindow::addOwner);
    connect(editOwnerBtn, &QPushButton::clicked, this, &MainWindow::editOwner);
    connect(deleteOwnerBtn, &QPushButton::clicked, this, &MainWindow:: deleteOwner);
    connect(refreshOwnersBtn, &QPushButton::clicked, this, &MainWindow::loadOwners);
    connect(alignOwnersBtn, &QPushButton:: clicked, this, [this]() {
        adjustColumnWidths(ownersTable);
        statusBar()->showMessage("Owners table aligned", 2000);
    });
    connect(viewOwnerDogsBtn, &QPushButton::clicked, this, &MainWindow::viewOwnerDogs);
    connect(ownersTable, &QTableWidget::cellDoubleClicked, this, &MainWindow::onOwnerDoubleClicked);
    connect(ownersTable->horizontalHeader(), &QHeaderView::sectionClicked, this, &MainWindow::onOwnersHeaderClicked);

    // Judges
    connect(addJudgeBtn, &QPushButton::clicked, this, &MainWindow::addJudge);
    connect(editJudgeBtn, &QPushButton::clicked, this, &MainWindow::editJudge);
    connect(deleteJudgeBtn, &QPushButton::clicked, this, &MainWindow:: deleteJudge);
    connect(refreshJudgesBtn, &QPushButton:: clicked, this, &MainWindow::loadJudges);
    connect(alignJudgesBtn, &QPushButton::clicked, this, [this]() {
        adjustColumnWidths(judgesTable);
        statusBar()->showMessage("Judges table aligned", 2000);
    });
    connect(judgesTable->horizontalHeader(), &QHeaderView::sectionClicked, this, &MainWindow:: onJudgesHeaderClicked);

    // Awards
    connect(addAwardBtn, &QPushButton::clicked, this, &MainWindow::addAward);
    connect(editAwardBtn, &QPushButton::clicked, this, &MainWindow:: editAward);
    connect(deleteAwardBtn, &QPushButton::clicked, this, &MainWindow::deleteAward);
    connect(refreshAwardsBtn, &QPushButton:: clicked, this, &MainWindow::loadAwards);
    connect(alignAwardsBtn, &QPushButton::clicked, this, [this]() {
        adjustColumnWidths(awardsTable);
        statusBar()->showMessage("Awards table aligned", 2000);
    });
    connect(awardsTable->horizontalHeader(), &QHeaderView::sectionClicked, this, &MainWindow::onAwardsHeaderClicked);

    // Search
    connect(searchBtn, &QPushButton::clicked, this, &MainWindow::searchData);
    connect(alignSearchBtn, &QPushButton::clicked, this, [this]() {
        adjustColumnWidths(searchResultsTable);
        statusBar()->showMessage("Search results aligned", 2000);
    });
    connect(searchResultsTable, &QTableWidget::cellDoubleClicked, this, &MainWindow::onSearchResultDoubleClicked);

    // Initial button states
    editDogBtn->setEnabled(false);
    deleteDogBtn->setEnabled(false);

    connect(ownersTable, &QTableWidget::itemSelectionChanged,
            this, &MainWindow::onOwnerSelectionChanged);
    connect(judgesTable, &QTableWidget::itemSelectionChanged,
            this, &MainWindow::onJudgeSelectionChanged);
    connect(awardsTable, &QTableWidget::itemSelectionChanged,
            this, &MainWindow::onAwardSelectionChanged);
}

void MainWindow::createMenuBar() {
    QMenuBar *menuBar = new QMenuBar(this);
    setMenuBar(menuBar);

    // ==================== FILE MENU ====================
    QMenu *fileMenu = menuBar->addMenu("File");

    QAction *refreshAction = fileMenu->addAction("Refresh All Data");
    refreshAction->setShortcut(QKeySequence::Refresh);
    connect(refreshAction, &QAction::triggered, this, &MainWindow:: refreshAllData);

    fileMenu->addSeparator();

    QAction *exportXmlAction = fileMenu->addAction("Export to XML.. .");
    exportXmlAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_E));
    connect(exportXmlAction, &QAction::triggered, this, &MainWindow::saveToXml);

    QAction *viewXmlAction = fileMenu->addAction("View XML File...");
    connect(viewXmlAction, &QAction:: triggered, this, &MainWindow::loadFromXml);

    QAction *importXmlAction = fileMenu->addAction("Import from XML...");
    importXmlAction->setShortcut(QKeySequence(Qt:: CTRL | Qt::Key_I));
    connect(importXmlAction, &QAction::triggered, this, &MainWindow::importFromXml);

    fileMenu->addSeparator();

    QAction *exitAction = fileMenu->addAction("Exit");
    exitAction->setShortcut(QKeySequence:: Quit);
    connect(exitAction, &QAction::triggered, this, &QMainWindow::close);

    QMenu *viewMenu = menuBar->addMenu("View");

    QAction *alignAction = viewMenu->addAction("Align Table Columns");
    alignAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_L));
    connect(alignAction, &QAction::triggered, this, &MainWindow::alignCurrentTable);

    viewMenu->addSeparator();

    QMenu *themeMenu = viewMenu->addMenu("Theme");

    QActionGroup *themeGroup = new QActionGroup(this);
    themeGroup->setExclusive(true);

    lightThemeAction = themeMenu->addAction("Light");
    lightThemeAction->setCheckable(true);
    lightThemeAction->setActionGroup(themeGroup);
    connect(lightThemeAction, &QAction:: triggered, this, &MainWindow::setLightTheme);

    darkThemeAction = themeMenu->addAction("Dark");
    darkThemeAction->setCheckable(true);
    darkThemeAction->setActionGroup(themeGroup);
    connect(darkThemeAction, &QAction::triggered, this, &MainWindow::setDarkTheme);

    // Устанавливаем текущую тему
    if (currentTheme.type == ThemeType::Light) {
        lightThemeAction->setChecked(true);
    } else {
        darkThemeAction->setChecked(true);
    }

    // ==================== REPORTS MENU ====================
    QMenu *reportsMenu = menuBar->addMenu("Reports");

    QAction *pdfAction = reportsMenu->addAction("Generate PDF Report...");
    pdfAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_P));
    connect(pdfAction, &QAction::triggered, this, &MainWindow::generatePdfReport);

    QAction *htmlAction = reportsMenu->addAction("Generate HTML Report...");
    htmlAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_H));
    connect(htmlAction, &QAction::triggered, this, &MainWindow::generateHtmlReport);

    reportsMenu->addSeparator();

    QAction *threadedAction = reportsMenu->addAction("Generate Threaded Report.. .");
    threadedAction->setShortcut(QKeySequence(Qt:: CTRL | Qt:: SHIFT | Qt::Key_R));
    connect(threadedAction, &QAction:: triggered, this, &MainWindow::generateMultithreadedReport);

    // ==================== LOGGING MENU ====================
    QMenu *logMenu = menuBar->addMenu("Logging");

    QAction *consoleAction = logMenu->addAction("Log to Console");
    consoleAction->setCheckable(true);
    consoleAction->setChecked(false);  // По умолчанию выключено
    connect(consoleAction, &QAction::toggled, this, [](bool enabled) {
        Logger::getInstance().enableConsoleOutput(enabled);
        if (enabled) {
            LOG_INFO("Console logging enabled");
        }
    });

    logMenu->addSeparator();

    QAction *openLogsAction = logMenu->addAction("Open Logs Folder");
    connect(openLogsAction, &QAction:: triggered, this, &MainWindow::openLogsFolder);

    QAction *cleanLogsAction = logMenu->addAction("Clean Old Logs");
    connect(cleanLogsAction, &QAction::triggered, this, [this]() {
        try {
            bool ok;
            int daysToKeep = QInputDialog::getInt(
                    this, "Clean Old Logs",
                    "Delete log files older than (days):",
                    7, 1, 365, 1, &ok
            );

            if (!ok) return;

            QProgressDialog progress("Cleaning old log files...", "Cancel", 0, 100, this);
            progress.setWindowModality(Qt::WindowModal);
            progress.setMinimumDuration(0);
            progress.setValue(30);
            QApplication::processEvents();

            Logger::getInstance().cleanOldLogs(daysToKeep);

            progress.setValue(100);
            QApplication::processEvents();

            QMessageBox msgBox(this);
            msgBox.setWindowTitle("Logs Cleaned");
            msgBox.setText(QString("Log files older than %1 days have been removed.").arg(daysToKeep));
            msgBox.setInformativeText("The logs folder has been cleaned successfully.");
            msgBox.setIcon(QMessageBox::Information);
            msgBox.setStandardButtons(QMessageBox::Ok);

            QPushButton *openFolderBtn = msgBox.addButton("Open Logs Folder", QMessageBox::ActionRole);
            msgBox.exec();

            if (msgBox.clickedButton() == openFolderBtn) {
                openLogsFolder();
            }

            LOG_INFO("Old logs cleaned (older than {} days)", daysToKeep);

        } catch (const std::exception& e) {
            QMessageBox::critical(this, "Error",
                                  QString("Failed to clean logs: %1").arg(e.what()));
            LOG_ERROR("Failed to clean logs: {}", e.what());
        }
    });

    // ==================== HELP MENU ====================
    QMenu *helpMenu = menuBar->addMenu("Help");

    QAction *aboutAction = helpMenu->addAction("About");
    connect(aboutAction, &QAction::triggered, this, [this]() {
        QMessageBox aboutBox(this);
        aboutBox. setWindowTitle("About");
        aboutBox.setIconPixmap(QApplication::style()->standardIcon(QStyle:: SP_MessageBoxInformation).pixmap(64, 64));
        aboutBox.setText("<h2>dog Exhibition Management System</h2>");
        aboutBox. setInformativeText(
                "<p>Version 1.0</p>"
                "<p>A modern application for managing dog exhibitions, "
                "including dogs, owners, judges, and awards.</p>"
                "<hr>"
                "<p><b>Features:</b></p>"
                "<ul>"
                "<li>Full CRUD operations for all entities</li>"
                "<li>Smart breed autocomplete</li>"
                "<li>judge specialization validation</li>"
                "<li>Advanced search functionality</li>"
                "<li>PDF and HTML report generation</li>"
                "<li>XML export/import</li>"
                "<li>Light and Dark themes</li>"
                "<li>Multithreaded report generation</li>"
                "</ul>"
                "<p>&copy; 2025 dog Exhibition Project</p>");
        aboutBox. exec();
    });
}

void MainWindow::alignCurrentTable() {
    int currentTab = tabWidget->currentIndex();
    QTableWidget* table = nullptr;

    switch (currentTab) {
        case 0: table = dogsTable; break;
        case 1: table = ownersTable; break;
        case 2: table = judgesTable; break;
        case 3: table = awardsTable; break;
        case 4: table = searchResultsTable; break;
        default: return;
    }

    if (table) {
        adjustColumnWidths(table);
        statusBar()->showMessage("Table columns aligned", 2000);
    }
}

bool MainWindow::containsDigits(const QString& text) {
    QRegularExpression digitRegex("\\d");
    return digitRegex. match(text).hasMatch();
}

// ==================== SORTING ====================

void MainWindow::sortTable(QTableWidget* table, int column, QMap<int, SortState>& sortStates,
                           const std::function<void()>& reloadFunction) {
    if (!table->horizontalHeaderItem(column)) return;

    QString header = table->horizontalHeaderItem(column)->text().toLower();
    if (header. contains("phone") || header.contains("address") || header.contains("specializations")) {
        return;
    }

    table->setSortingEnabled(false);

    SortState currentState = sortStates. value(column, SortState::None);

    // Инициализируем newState значением по умолчанию
    SortState newState = SortState::None;

    switch (currentState) {
        case SortState::None:
            newState = SortState::Descending;
            break;
        case SortState::Descending:
            newState = SortState::Ascending;
            break;
        case SortState:: Ascending:
            newState = SortState::None;
            break;
    }

    sortStates. clear();
    sortStates[column] = newState;

    if (newState == SortState::None) {
        reloadFunction();
        statusBar()->showMessage("Sort reset to original order", 2000);
    } else {
        Qt::SortOrder order = (newState == SortState::Descending) ? Qt::DescendingOrder : Qt::AscendingOrder;
        table->sortItems(column, order);

        QString orderText = (newState == SortState::Descending) ? "descending" : "ascending";
        statusBar()->showMessage(QString("Sorted by %1 (%2)").arg(header).arg(orderText), 2000);
    }
}

void MainWindow:: onDogsHeaderClicked(int logicalIndex) {
    dogsTable->setSortingEnabled(false);
    sortTable(dogsTable, logicalIndex, dogsSortState, [this]() {
        reloadDogsTable();
    });
}

void MainWindow::onOwnersHeaderClicked(int logicalIndex) {
    ownersTable->setSortingEnabled(false);
    sortTable(ownersTable, logicalIndex, ownersSortState, [this]() {
        reloadOwnersTable();
    });
}

void MainWindow::onJudgesHeaderClicked(int logicalIndex) {
    judgesTable->setSortingEnabled(false);
    sortTable(judgesTable, logicalIndex, judgesSortState, [this]() {
        reloadJudgesTable();
    });
}

void MainWindow::onAwardsHeaderClicked(int logicalIndex) {
    awardsTable->setSortingEnabled(false);
    sortTable(awardsTable, logicalIndex, awardsSortState, [this]() {
        reloadAwardsTable();
    });
}

// ==================== RELOAD METHODS ====================

void MainWindow::showEvent(QShowEvent *event) {
    QMainWindow::showEvent(event);

    // Устанавливаем равномерную ширину столбцов после отображения окна
    QTimer::singleShot(50, this, [this]() {
        adjustColumnWidths(dogsTable);
        adjustColumnWidths(ownersTable);
        adjustColumnWidths(judgesTable);
        adjustColumnWidths(awardsTable);
        adjustColumnWidths(searchResultsTable);
    });
}

void MainWindow:: reloadDogsTable() {
    dogsTable->setSortingEnabled(false);

    // Фильтруем собак если нужно
    std::vector<dog> dogsToShow;
    for (const auto& dog : originalDogs) {
        if (showOnlyWithAwards && dog.awards.empty()) {
            continue;  // Пропускаем собак без наград
        }
        dogsToShow.push_back(dog);
    }

    dogsTable->setRowCount(static_cast<int>(dogsToShow.size()));

    // Вычисляем максимум наград для градиента (от показываемых собак)
    int maxAwards = 0;
    for (const auto& dog : dogsToShow) {
        maxAwards = std:: max(maxAwards, static_cast<int>(dog.awards.size()));
    }

    for (size_t i = 0; i < dogsToShow.size(); ++i) {
        const auto& dog = dogsToShow[i];

        QTableWidgetItem* idItem = new QTableWidgetItem();
        idItem->setData(Qt:: DisplayRole, dog. id);
        dogsTable->setItem(static_cast<int>(i), 0, idItem);

        dogsTable->setItem(static_cast<int>(i), 1,
                           new QTableWidgetItem(QString::fromStdString(dog.name)));
        dogsTable->setItem(static_cast<int>(i), 2,
                           new QTableWidgetItem(QString::fromStdString(dog.breed)));
        dogsTable->setItem(static_cast<int>(i), 3,
                           new QTableWidgetItem(QString::fromStdString(dog. ownerName)));

        QTableWidgetItem* awardsItem = new QTableWidgetItem();
        int awardsCount = static_cast<int>(dog.awards. size());
        awardsItem->setData(Qt::DisplayRole, awardsCount);

        // Градиентный цвет для наград
        QColor color = getAwardColor(awardsCount, maxAwards);
        awardsItem->setForeground(color);
        awardsItem->setFont(QFont(awardsItem->font().family(), -1, QFont:: Bold));

        dogsTable->setItem(static_cast<int>(i), 4, awardsItem);
    }

    dogsTable->setSortingEnabled(true);
    adjustColumnWidths(dogsTable);

    // Сообщение в статус-бар
    if (showOnlyWithAwards) {
        statusBar()->showMessage(
                QString("Showing %1 dog(s) with awards (from %2 total)")
                        .arg(dogsToShow.size())
                        .arg(originalDogs.size()),
                3000);
    }
}

void MainWindow:: reloadOwnersTable() {
    ownersTable->setSortingEnabled(false);
    ownersTable->setRowCount(static_cast<int>(originalOwners.size()));

    for (size_t i = 0; i < originalOwners. size(); ++i) {
        const auto& owner = originalOwners[i];

        QTableWidgetItem* idItem = new QTableWidgetItem();
        idItem->setData(Qt::DisplayRole, owner.id);
        ownersTable->setItem(static_cast<int>(i), 0, idItem);

        ownersTable->setItem(static_cast<int>(i), 1, new QTableWidgetItem(QString::fromStdString(owner.firstName)));
        ownersTable->setItem(static_cast<int>(i), 2, new QTableWidgetItem(QString::fromStdString(owner.lastName)));
        ownersTable->setItem(static_cast<int>(i), 3, new QTableWidgetItem(QString:: fromStdString(owner.phone)));

        QTableWidgetItem* addressItem = new QTableWidgetItem(QString::fromStdString(owner.address));
        addressItem->setToolTip(QString:: fromStdString(owner.address));
        ownersTable->setItem(static_cast<int>(i), 4, addressItem);
    }

    //adjustColumnWidths(ownersTable);
}

void MainWindow::reloadJudgesTable() {
    judgesTable->setSortingEnabled(false);
    judgesTable->setRowCount(static_cast<int>(originalJudges.size()));

    for (size_t i = 0; i < originalJudges. size(); ++i) {
        const auto& judge = originalJudges[i];

        QTableWidgetItem* idItem = new QTableWidgetItem();
        idItem->setData(Qt:: DisplayRole, judge. id);
        judgesTable->setItem(static_cast<int>(i), 0, idItem);

        judgesTable->setItem(static_cast<int>(i), 1, new QTableWidgetItem(QString::fromStdString(judge.firstName)));
        judgesTable->setItem(static_cast<int>(i), 2, new QTableWidgetItem(QString::fromStdString(judge.lastName)));
        judgesTable->setItem(static_cast<int>(i), 3, new QTableWidgetItem(QString::fromStdString(judge.phone)));

        QStringList specs;
        for (const auto& spec : judge.specializations) {
            specs << QString::fromStdString(spec);
        }
        QString specsText = specs. join(", ");
        QTableWidgetItem* specsItem = new QTableWidgetItem(specsText);
        specsItem->setToolTip(specsText);
        judgesTable->setItem(static_cast<int>(i), 4, specsItem);
    }

    //adjustColumnWidths(judgesTable);
}

void MainWindow::reloadAwardsTable() {
    awardsTable->setSortingEnabled(false);
    awardsTable->setRowCount(static_cast<int>(originalAwards. size()));

    for (size_t i = 0; i < originalAwards. size(); ++i) {
        const auto& award = originalAwards[i];

        QTableWidgetItem* idItem = new QTableWidgetItem();
        idItem->setData(Qt::DisplayRole, award.id);
        awardsTable->setItem(static_cast<int>(i), 0, idItem);

        awardsTable->setItem(static_cast<int>(i), 1, new QTableWidgetItem(QString:: fromStdString(award.name)));
        awardsTable->setItem(static_cast<int>(i), 2, new QTableWidgetItem(QString::fromStdString(award. date)));
        awardsTable->setItem(static_cast<int>(i), 3, new QTableWidgetItem(QString::fromStdString(award.dogName)));
        awardsTable->setItem(static_cast<int>(i), 4, new QTableWidgetItem(QString::fromStdString(award.dogBreed)));
        awardsTable->setItem(static_cast<int>(i), 5, new QTableWidgetItem(QString::fromStdString(award.judgeName)));
    }

    //adjustColumnWidths(awardsTable);
}

// ==================== HELPER FUNCTIONS FOR SEARCH FIELDS ====================

MainWindow::OwnerSearchResult MainWindow::createOwnerSearchField(QWidget* parent) {
    OwnerSearchResult result;
    result.lineEdit = new QLineEdit(parent);
    result.lineEdit->setPlaceholderText("Start typing owner name...");

    // Получаем всех владельцев
    auto owners = database->getAllOwners();
    QStringList searchList;

    for (const auto& o : owners) {
        // Формируем строку: "Имя Фамилия (Телефон)" для уникальности
        QString label = QString::fromStdString(o.firstName + " " + o.lastName);
        if (!o.phone.empty()) {
            label += " (" + QString::fromStdString(o.phone) + ")";
        }

        searchList << label;
        result.ownerMap[label] = o.id;
    }

    // Подключаем ваш кастомный комплитер (как в Breed)
    auto* completer = new PrioritizedCompleter(searchList, result.lineEdit);
    result.lineEdit->setCompleter(completer);

    return result;
}

MainWindow::DogSearchResult MainWindow::createDogSearchField(QWidget* parent) {
    DogSearchResult result;
    result.lineEdit = new QLineEdit(parent);
    result.lineEdit->setPlaceholderText("Start typing dog name...");

    auto dogs = database->getAllDogs();
    QStringList searchList;

    for (const auto& d : dogs) {
        // Формируем строку: "Кличка (Порода)"
        QString label = QString::fromStdString(d.name + " (" + d.breed + ")");
        searchList << label;
        result.dogMap[label] = d.id;
    }

    auto* completer = new PrioritizedCompleter(searchList, result.lineEdit);
    result.lineEdit->setCompleter(completer);

    return result;
}

MainWindow::JudgeSearchResult MainWindow::createJudgeSearchField(QWidget* parent) {
    JudgeSearchResult result;
    result.lineEdit = new QLineEdit(parent);
    result.lineEdit->setPlaceholderText("Start typing judge name...");

    auto judges = database->getAllJudges();
    QStringList searchList;

    for (const auto& j : judges) {
        QString label = QString::fromStdString(j.firstName + " " + j.lastName);
        searchList << label;
        result.judgeMap[label] = j.id;
    }

    auto* completer = new PrioritizedCompleter(searchList, result.lineEdit);
    result.lineEdit->setCompleter(completer);

    return result;
}

// ==================== DOGS CRUD ====================

void MainWindow::scrollToLastRow(QTableWidget* table) {
    if (table && table->rowCount() > 0) {
        table->scrollToBottom();
        table->selectRow(table->rowCount() - 1);
    }
}

void MainWindow::addDog() {
    LOG_DEBUG("Opening add dog dialog");

    try {
        if (! database || !database->isConnected()) {
            throw DatabaseConnectionException();
        }

        auto owners = database->getAllOwners();
        if (owners.empty()) {
            showValidationError("Please add at least one owner before adding a dog");
            return;
        }

        QDialog dialog(this);
        dialog.setWindowTitle("Add New dog");
        dialog.setMinimumWidth(400);

        QVBoxLayout *mainLayout = new QVBoxLayout(&dialog);
        mainLayout->setSpacing(15);
        mainLayout->setContentsMargins(20, 20, 20, 20);

        QFormLayout *formLayout = new QFormLayout();
        formLayout->setSpacing(12);

        // Имя собаки
        QLineEdit *nameEdit = new QLineEdit();
        nameEdit->setPlaceholderText("Enter dog name...");
        nameEdit->setMaxLength(Validator::MAX_DOG_NAME_LENGTH);

        // Порода с автодополнением
        QLineEdit *breedEdit = createLineEditWithCompleter(
                getBreedsList(),
                "Start typing breed.. .",
                &dialog
        );
        breedEdit->setMaxLength(Validator::MAX_BREED_LENGTH);

        // Владелец
        QComboBox *ownerCombo = new QComboBox();
        for (const auto& owner : owners) {
            ownerCombo->addItem(
                    QString("%1 %2")
                            .arg(QString:: fromStdString(owner.firstName))
                            .arg(QString::fromStdString(owner.lastName)),
                    owner.id
            );
        }

        formLayout->addRow("Name:", nameEdit);
        formLayout->addRow("Breed:", breedEdit);
        formLayout->addRow("owner:", ownerCombo);

        mainLayout->addLayout(formLayout);

        // Подсказка
        QLabel *hintLabel = new QLabel(
                "<small style='color: gray;'>"
                "Breed field has autocomplete - start typing to see suggestions"
                "</small>"
        );
        mainLayout->addWidget(hintLabel);

        QDialogButtonBox *buttonBox = new QDialogButtonBox(
                QDialogButtonBox::Ok | QDialogButtonBox:: Cancel);
        mainLayout->addWidget(buttonBox);

        connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

        if (dialog.exec() == QDialog::Accepted) {
            QString name = nameEdit->text();
            QString breed = breedEdit->text();
            int ownerId = ownerCombo->currentData().toInt();

            auto nameResult = Validator::validateDogName(name);
            if (! nameResult.isValid) {
                showValidationError(nameResult.errorMessage);
                return;
            }

            auto breedResult = Validator::validateBreed(breed);
            if (!breedResult.isValid) {
                showValidationError(breedResult.errorMessage);
                return;
            }

            database->addDog(
                    nameResult.formattedValue. toStdString(),
                    breedResult.formattedValue.toStdString(),
                    ownerId
            );

            LOG_INFO("dog '{}' added successfully", nameResult.formattedValue. toStdString());
            updateBreedsCache();
            loadDogs();
            dogsTable->setSortingEnabled(false);
            scrollToLastRow(dogsTable);

            showSuccess("Success",
                        QString("dog '%1' has been added successfully!")
                                .arg(nameResult.formattedValue));
        }

    } catch (const std::exception& e) {
        handleException(e, "Add dog Error");
    }
}

void MainWindow:: editDog() {
    LOG_DEBUG("Opening edit dog dialog");

    try {
        int row = dogsTable->currentRow();
        if (row < 0) {
            showValidationError("Please select a dog to edit");
            return;
        }

        if (!database || !database->isConnected()) {
            throw DatabaseConnectionException();
        }

        int dogId = dogsTable->item(row, 0)->data(Qt::DisplayRole).toInt();
        dog dog = database->getDogById(dogId);
        auto owners = database->getAllOwners();

        QDialog dialog(this);
        dialog.setWindowTitle("Edit dog");
        dialog.setMinimumWidth(400);

        QVBoxLayout *mainLayout = new QVBoxLayout(&dialog);
        mainLayout->setSpacing(15);
        mainLayout->setContentsMargins(20, 20, 20, 20);

        QFormLayout *formLayout = new QFormLayout();
        formLayout->setSpacing(12);

        QLabel *idLabel = new QLabel(QString::number(dogId));
        idLabel->setStyleSheet("color: gray; font-weight: bold;");

        QLineEdit *nameEdit = new QLineEdit(QString::fromStdString(dog.name));
        nameEdit->setMaxLength(Validator:: MAX_DOG_NAME_LENGTH);

        // Порода с автодополнением
        QLineEdit *breedEdit = createLineEditWithCompleter(
                getBreedsList(),
                "Start typing breed...",
                &dialog
        );
        breedEdit->setText(QString::fromStdString(dog. breed));
        breedEdit->setMaxLength(Validator::MAX_BREED_LENGTH);

        QComboBox *ownerCombo = new QComboBox();
        int currentOwnerIndex = 0;
        for (size_t i = 0; i < owners.size(); ++i) {
            const auto& owner = owners[i];
            ownerCombo->addItem(
                    QString("%1 %2")
                            .arg(QString:: fromStdString(owner.firstName))
                            .arg(QString::fromStdString(owner.lastName)),
                    owner. id
            );
            if (owner. id == dog. ownerId) {
                currentOwnerIndex = static_cast<int>(i);
            }
        }
        ownerCombo->setCurrentIndex(currentOwnerIndex);

        formLayout->addRow("ID:", idLabel);
        formLayout->addRow("Name:", nameEdit);
        formLayout->addRow("Breed:", breedEdit);
        formLayout->addRow("owner:", ownerCombo);

        mainLayout->addLayout(formLayout);

        // Показываем награды если есть
        if (! dog.awards.empty()) {
            QGroupBox *awardsGroup = new QGroupBox(
                    QString("Awards (%1)").arg(dog.awards. size()));
            QVBoxLayout *awardsLayout = new QVBoxLayout(awardsGroup);

            QListWidget *awardsList = new QListWidget();
            awardsList->setMaximumHeight(100);
            for (const auto& award :  dog.awards) {
                awardsList->addItem(QString("%1 (%2)")
                                            .arg(QString::fromStdString(award.name))
                                            .arg(QString::fromStdString(award. date)));
            }
            awardsLayout->addWidget(awardsList);
            mainLayout->addWidget(awardsGroup);
        }

        QDialogButtonBox *buttonBox = new QDialogButtonBox(
                QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        mainLayout->addWidget(buttonBox);

        connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

        if (dialog. exec() == QDialog::Accepted) {
            QString name = nameEdit->text();
            QString breed = breedEdit->text();
            int ownerId = ownerCombo->currentData().toInt();

            auto nameResult = Validator::validateDogName(name);
            if (!nameResult.isValid) {
                showValidationError(nameResult.errorMessage);
                return;
            }

            auto breedResult = Validator::validateBreed(breed);
            if (!breedResult. isValid) {
                showValidationError(breedResult. errorMessage);
                return;
            }

            database->updateDog(dogId,
                                nameResult. formattedValue. toStdString(),
                                breedResult.formattedValue.toStdString(),
                                ownerId
            );

            LOG_INFO("dog ID {} updated successfully", dogId);
            updateBreedsCache();
            loadDogs();

            showSuccess("Success",
                        QString("dog '%1' has been updated successfully!")
                                .arg(nameResult.formattedValue));
        }

    } catch (const std::exception& e) {
        handleException(e, "Edit dog Error");
    }
}

void MainWindow::deleteDog() {
    LOG_DEBUG("Deleting dog");

    try {
        int row = dogsTable->currentRow();
        if (row < 0) {
            showValidationError("Please select a dog to delete");
            return;
        }

        if (!database || !database->isConnected()) {
            throw DatabaseConnectionException();
        }

        int dogId = dogsTable->item(row, 0)->data(Qt::DisplayRole).toInt();
        QString dogName = dogsTable->item(row, 1)->text();

        QMessageBox msgBox(this);
        msgBox.setWindowTitle("Confirm Deletion");
        msgBox.setText(QString("Are you sure you want to delete dog '%1'?").arg(dogName));
        msgBox.setInformativeText("All associated awards will also be deleted.\nThis action cannot be undone.");
        msgBox.setIcon(QMessageBox::Warning);
        msgBox.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
        msgBox.setDefaultButton(QMessageBox::No);

        if (msgBox.exec() == QMessageBox::Yes) {
            database->deleteDog(dogId);

            LOG_INFO("dog ID {} deleted successfully", dogId);
            updateBreedsCache();
            loadDogs();
            loadAwards();

            showSuccess("Success", QString("dog '%1' has been deleted. ").arg(dogName));
        }

    } catch (const std::exception& e) {
        handleException(e, "Delete dog Error");
    }
}

void MainWindow::onDogSelectionChanged() {
    bool hasSelection = dogsTable->currentRow() >= 0;
    editDogBtn->setEnabled(hasSelection);
    deleteDogBtn->setEnabled(hasSelection);
}

void MainWindow::onDogDoubleClicked(int row, int column) {
    Q_UNUSED(column);

    if (row < 0 || row >= dogsTable->rowCount()) {
        return;
    }

    QTableWidgetItem* idItem = dogsTable->item(row, 0);
    if (! idItem) {
        return;
    }

    int dogId = idItem->data(Qt:: DisplayRole).toInt();

    // Используем данные из originalDogs вместо запроса к БД
    dog* foundDog = nullptr;
    for (auto& dog : originalDogs) {
        if (dog.id == dogId) {
            foundDog = &dog;
            break;
        }
    }

    if (! foundDog) {
        // Если не нашли в кэше, попробуем загрузить из БД
        try {
            dog dog = database->getDogById(dogId);

            QDialog dialog(this);
            dialog. setWindowTitle("dog Details");
            dialog.setMinimumSize(450, 400);

            QVBoxLayout *layout = new QVBoxLayout(&dialog);
            layout->setSpacing(16);
            layout->setContentsMargins(20, 20, 20, 20);

            QLabel *infoLabel = new QLabel(QString(
                    "<h2>%1</h2>"
                    "<p><b>ID:</b> %2</p>"
                    "<p><b>Breed:</b> %3</p>"
                    "<p><b>owner:</b> %4</p>")
                                                   .arg(QString::fromStdString(dog. name))
                                                   .arg(dog.id)
                                                   .arg(QString::fromStdString(dog. breed))
                                                   .arg(QString::fromStdString(dog. ownerName)));
            infoLabel->setStyleSheet("padding: 16px; border-radius: 8px;");
            layout->addWidget(infoLabel);

            QLabel *awardsHeader = new QLabel(QString("<h3>Awards (%1)</h3>").arg(dog.awards.size()));
            layout->addWidget(awardsHeader);

            if (dog.awards.empty()) {
                QLabel *noAwardsLabel = new QLabel("This dog has no awards yet.");
                noAwardsLabel->setStyleSheet("color: gray; padding: 12px;");
                layout->addWidget(noAwardsLabel);
            } else {
                QTableWidget *awardsTableWidget = new QTableWidget(&dialog);
                awardsTableWidget->setColumnCount(3);
                awardsTableWidget->setHorizontalHeaderLabels({"award", "Date", "judge"});
                awardsTableWidget->setRowCount(static_cast<int>(dog.awards.size()));
                awardsTableWidget->horizontalHeader()->setStretchLastSection(true);
                awardsTableWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);
                awardsTableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
                awardsTableWidget->verticalHeader()->setVisible(false);
                awardsTableWidget->setShowGrid(false);
                awardsTableWidget->setAlternatingRowColors(true);

                for (size_t i = 0; i < dog.awards.size(); ++i) {
                    const auto& award = dog.awards[i];
                    awardsTableWidget->setItem(static_cast<int>(i), 0,
                                               new QTableWidgetItem(QString::fromStdString(award. name)));
                    awardsTableWidget->setItem(static_cast<int>(i), 1,
                                               new QTableWidgetItem(QString::fromStdString(award.date)));
                    awardsTableWidget->setItem(static_cast<int>(i), 2,
                                               new QTableWidgetItem(QString::fromStdString(award.judgeName)));
                }
                awardsTableWidget->resizeColumnsToContents();
                layout->addWidget(awardsTableWidget);
            }

            QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox:: Ok, &dialog);
            connect(buttonBox, &QDialogButtonBox:: accepted, &dialog, &QDialog::accept);
            layout->addWidget(buttonBox);

            dialog.exec();

        } catch (const std::exception& e) {
            handleException(e, "dog Details Error");
        }
        return;
    }

    // Используем данные из кэша
    const dog& dog = *foundDog;

    QDialog dialog(this);
    dialog.setWindowTitle("dog Details");
    dialog.setMinimumSize(450, 400);

    QVBoxLayout *layout = new QVBoxLayout(&dialog);
    layout->setSpacing(16);
    layout->setContentsMargins(20, 20, 20, 20);

    QLabel *infoLabel = new QLabel(QString(
            "<h2>%1</h2>"
            "<p><b>ID:</b> %2</p>"
            "<p><b>Breed:</b> %3</p>"
            "<p><b>owner:</b> %4</p>")
                                           .arg(QString::fromStdString(dog.name))
                                           .arg(dog.id)
                                           .arg(QString::fromStdString(dog.breed))
                                           .arg(QString::fromStdString(dog.ownerName)));
    infoLabel->setStyleSheet("padding: 16px; border-radius: 8px;");
    layout->addWidget(infoLabel);

    QLabel *awardsHeader = new QLabel(QString("<h3>Awards (%1)</h3>").arg(dog.awards.size()));
    layout->addWidget(awardsHeader);

    if (dog.awards.empty()) {
        QLabel *noAwardsLabel = new QLabel("This dog has no awards yet.");
        noAwardsLabel->setStyleSheet("color: gray; padding: 12px;");
        layout->addWidget(noAwardsLabel);
    } else {
        QTableWidget *awardsTableWidget = new QTableWidget(&dialog);
        awardsTableWidget->setColumnCount(3);
        awardsTableWidget->setHorizontalHeaderLabels({"award", "Date", "judge"});
        awardsTableWidget->setRowCount(static_cast<int>(dog. awards.size()));
        awardsTableWidget->horizontalHeader()->setStretchLastSection(true);
        awardsTableWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);
        awardsTableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
        awardsTableWidget->verticalHeader()->setVisible(false);
        awardsTableWidget->setShowGrid(false);
        awardsTableWidget->setAlternatingRowColors(true);

        for (size_t i = 0; i < dog.awards.size(); ++i) {
            const auto& award = dog.awards[i];
            awardsTableWidget->setItem(static_cast<int>(i), 0,
                                       new QTableWidgetItem(QString::fromStdString(award. name)));
            awardsTableWidget->setItem(static_cast<int>(i), 1,
                                       new QTableWidgetItem(QString::fromStdString(award.date)));
            awardsTableWidget->setItem(static_cast<int>(i), 2,
                                       new QTableWidgetItem(QString::fromStdString(award.judgeName)));
        }
        awardsTableWidget->resizeColumnsToContents();
        layout->addWidget(awardsTableWidget);
    }

    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok, &dialog);
    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    layout->addWidget(buttonBox);

    dialog.exec();
}

// ==================== OWNERS CRUD ====================

void MainWindow::addOwner() {
    LOG_DEBUG("Opening add owner dialog");

    try {
        if (!database || !database->isConnected()) {
            throw DatabaseConnectionException();
        }

        QDialog dialog(this);
        dialog.setWindowTitle("Add New owner");
        dialog.setMinimumWidth(450);

        QFormLayout form(&dialog);
        form.setSpacing(12);
        form.setContentsMargins(20, 20, 20, 20);

        QLineEdit *firstNameEdit = new QLineEdit(&dialog);
        firstNameEdit->setPlaceholderText("Enter first name.. .");
        firstNameEdit->setMaxLength(Validator::MAX_NAME_LENGTH);

        QLineEdit *lastNameEdit = new QLineEdit(&dialog);
        lastNameEdit->setPlaceholderText("Enter last name...");
        lastNameEdit->setMaxLength(Validator::MAX_SURNAME_LENGTH);

        QLineEdit *phoneEdit = new QLineEdit(&dialog);
        phoneEdit->setPlaceholderText("89001234567 or +7(900)123-45-67");
        phoneEdit->setMaxLength(Validator::MAX_PHONE_LENGTH);

        QLineEdit *addressEdit = new QLineEdit(&dialog);
        addressEdit->setPlaceholderText("City, Street, Building.. .");
        addressEdit->setMaxLength(Validator::MAX_ADDRESS_LENGTH);

        form.addRow("First Name:", firstNameEdit);
        form.addRow("Last Name:", lastNameEdit);
        form.addRow("Phone:", phoneEdit);
        form.addRow("Address:", addressEdit);

        QLabel *hintLabel = new QLabel(
                "<small style='color: gray;'>"
                "Names:  letters only, hyphens, apostrophes (no numbers)<br>"
                "Phone: 10-15 digits, will be formatted automatically"
                "</small>", &dialog);
        form.addRow(hintLabel);

        QDialogButtonBox buttonBox(QDialogButtonBox:: Ok | QDialogButtonBox:: Cancel,
                                   Qt::Horizontal, &dialog);
        form.addRow(&buttonBox);

        connect(&buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        connect(&buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

        if (dialog.exec() == QDialog::Accepted) {
            QString firstName = firstNameEdit->text();
            QString lastName = lastNameEdit->text();
            QString phone = phoneEdit->text();
            QString address = addressEdit->text();

            auto firstNameResult = Validator::validatePersonName(firstName, "First name");
            if (!firstNameResult.isValid) {
                showValidationError(firstNameResult.errorMessage);
                return;
            }

            auto lastNameResult = Validator:: validatePersonSurname(lastName, "Last name");
            if (!lastNameResult.isValid) {
                showValidationError(lastNameResult. errorMessage);
                return;
            }

            auto phoneResult = Validator::validatePhone(phone);
            if (!phoneResult.isValid) {
                showValidationError(phoneResult.errorMessage);
                return;
            }

            auto addressResult = Validator:: validateAddress(address);
            if (!addressResult.isValid) {
                showValidationError(addressResult.errorMessage);
                return;
            }

            database->addOwner(
                    firstNameResult.formattedValue. toStdString(),
                    lastNameResult.formattedValue. toStdString(),
                    phoneResult.formattedValue.toStdString(),
                    addressResult.formattedValue.toStdString()
            );

            LOG_INFO("owner '{} {}' added successfully",
                     firstNameResult.formattedValue. toStdString(),
                     lastNameResult.formattedValue. toStdString());
            loadOwners();
            ownersTable->setSortingEnabled(false);

            scrollToLastRow(ownersTable);
            showSuccess("Success",
                        QString("owner '%1 %2' has been added successfully!")
                                .arg(firstNameResult.formattedValue)
                                .arg(lastNameResult.formattedValue));
        }

    } catch (const std::exception& e) {
        handleException(e, "Add owner Error");
    }
}

void MainWindow::editOwner() {
    LOG_DEBUG("Opening edit owner dialog");

    try {
        int row = ownersTable->currentRow();
        if (row < 0) {
            showValidationError("Please select an owner to edit");
            return;
        }

        if (!database || !database->isConnected()) {
            throw DatabaseConnectionException();
        }

        int ownerId = ownersTable->item(row, 0)->data(Qt::DisplayRole).toInt();

        // ЗАГРУЖАЕМ ДАННЫЕ ДО ДИАЛОГА
        owner owner = database->getOwnerById(ownerId);

        QDialog dialog(this);
        dialog.setWindowTitle("Edit owner");
        dialog.setMinimumWidth(450);

        QFormLayout form(&dialog);
        form.setSpacing(12);
        form.setContentsMargins(20, 20, 20, 20);

        QLabel *idLabel = new QLabel(QString:: number(ownerId), &dialog);
        idLabel->setStyleSheet("color: gray;");

        QLineEdit *firstNameEdit = new QLineEdit(QString::fromStdString(owner. firstName), &dialog);
        firstNameEdit->setMaxLength(Validator::MAX_NAME_LENGTH);

        QLineEdit *lastNameEdit = new QLineEdit(QString::fromStdString(owner.lastName), &dialog);
        lastNameEdit->setMaxLength(Validator::MAX_SURNAME_LENGTH);

        QLineEdit *phoneEdit = new QLineEdit(QString::fromStdString(owner.phone), &dialog);
        phoneEdit->setMaxLength(Validator::MAX_PHONE_LENGTH);

        QLineEdit *addressEdit = new QLineEdit(QString::fromStdString(owner.address), &dialog);
        addressEdit->setMaxLength(Validator::MAX_ADDRESS_LENGTH);

        form.addRow("ID:", idLabel);
        form.addRow("First Name:", firstNameEdit);
        form.addRow("Last Name:", lastNameEdit);
        form.addRow("Phone:", phoneEdit);
        form.addRow("Address:", addressEdit);

        QDialogButtonBox buttonBox(QDialogButtonBox:: Ok | QDialogButtonBox:: Cancel,
                                   Qt:: Horizontal, &dialog);
        form.addRow(&buttonBox);

        connect(&buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        connect(&buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog:: reject);

        if (dialog. exec() == QDialog::Accepted) {
            QString firstName = firstNameEdit->text();
            QString lastName = lastNameEdit->text();
            QString phone = phoneEdit->text();
            QString address = addressEdit->text();

            auto firstNameResult = Validator::validatePersonName(firstName, "First name");
            if (!firstNameResult. isValid) {
                showValidationError(firstNameResult.errorMessage);
                return;
            }

            auto lastNameResult = Validator::validatePersonSurname(lastName, "Last name");
            if (!lastNameResult.isValid) {
                showValidationError(lastNameResult.errorMessage);
                return;
            }

            auto phoneResult = Validator::validatePhone(phone);
            if (!phoneResult.isValid) {
                showValidationError(phoneResult.errorMessage);
                return;
            }

            auto addressResult = Validator::validateAddress(address);
            if (!addressResult.isValid) {
                showValidationError(addressResult. errorMessage);
                return;
            }

            database->updateOwner(ownerId,
                                  firstNameResult.formattedValue. toStdString(),
                                  lastNameResult.formattedValue. toStdString(),
                                  phoneResult.formattedValue.toStdString(),
                                  addressResult.formattedValue.toStdString()
            );

            LOG_INFO("owner ID {} updated successfully", ownerId);
            loadOwners();
            loadDogs();

            showSuccess("Success",
                        QString("owner '%1 %2' has been updated successfully!")
                                .arg(firstNameResult.formattedValue)
                                .arg(lastNameResult.formattedValue));
        }

    } catch (const std::exception& e) {
        handleException(e, "Edit owner Error");
    }
}

void MainWindow::showDogAwardsDialog(const dog& dog) {
    QDialog dialog(this);
    dialog.setWindowTitle(QString("Awards for %1").arg(QString::fromStdString(dog.name)));
    dialog.setMinimumSize(500, 400);

    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(12);

    QLabel* headerLabel = new QLabel(
            QString("<h3>Awards for %1</h3><p>Breed: %2 | Total awards: %3</p>")
                    .arg(QString:: fromStdString(dog.name))
                    .arg(QString::fromStdString(dog.breed))
                    .arg(dog.awards.size())
    );
    layout->addWidget(headerLabel);

    QTableWidget* dialogAwardsTable = new QTableWidget();  // Переименовано!
    dialogAwardsTable->setColumnCount(3);
    dialogAwardsTable->setHorizontalHeaderLabels({"award Name", "Date", "judge"});
    dialogAwardsTable->setRowCount(static_cast<int>(dog.awards.size()));
    dialogAwardsTable->setEditTriggers(QAbstractItemView:: NoEditTriggers);
    dialogAwardsTable->setSelectionBehavior(QAbstractItemView:: SelectRows);
    dialogAwardsTable->setAlternatingRowColors(true);
    dialogAwardsTable->horizontalHeader()->setStretchLastSection(true);
    dialogAwardsTable->verticalHeader()->setVisible(false);

    for (size_t i = 0; i < dog.awards.size(); ++i) {
        const auto& award = dog.awards[i];

        dialogAwardsTable->setItem(static_cast<int>(i), 0,
                                   new QTableWidgetItem(QString::fromStdString(award.name)));
        dialogAwardsTable->setItem(static_cast<int>(i), 1,
                                   new QTableWidgetItem(QString::fromStdString(award. date)));
        dialogAwardsTable->setItem(static_cast<int>(i), 2,
                                   new QTableWidgetItem(QString:: fromStdString(award.judgeName)));
    }

    dialogAwardsTable->resizeColumnsToContents();
    layout->addWidget(dialogAwardsTable);

    QDialogButtonBox* buttonBox = new QDialogButtonBox(QDialogButtonBox::Close);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttonBox);

    dialog.exec();
}

void MainWindow::deleteOwner() {
    LOG_DEBUG("Deleting owner");

    try {
        int row = ownersTable->currentRow();
        if (row < 0) {
            showValidationError("Please select an owner to delete");
            return;
        }

        if (!database || !database->isConnected()) {
            throw DatabaseConnectionException();
        }

        int ownerId = ownersTable->item(row, 0)->data(Qt::DisplayRole).toInt();
        QString ownerName = ownersTable->item(row, 1)->text() + " " + ownersTable->item(row, 2)->text();

        QMessageBox msgBox(this);
        msgBox.setWindowTitle("Confirm Deletion");
        msgBox.setText(QString("Are you sure you want to delete owner '%1'?").arg(ownerName));
        msgBox.setInformativeText("This action cannot be undone.");
        msgBox.setIcon(QMessageBox::Warning);
        msgBox.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
        msgBox.setDefaultButton(QMessageBox::No);

        if (msgBox.exec() == QMessageBox::Yes) {
            database->deleteOwner(ownerId);

            LOG_INFO("owner ID {} deleted successfully", ownerId);
            loadOwners();

            showSuccess("Success", QString("owner '%1' has been deleted. ").arg(ownerName));
        }

    } catch (const DependencyException& e) {
        QMessageBox::warning(this, "Cannot Delete",
                             QString("Cannot delete this owner because they have registered dogs.\n\n"
                                     "Please reassign or delete the dogs first.\n\n"
                                     "Details: %1").arg(e.what()));
    } catch (const std::exception& e) {
        handleException(e, "Delete owner Error");
    }
}

void MainWindow:: viewOwnerDogs() {
    LOG_DEBUG("Viewing owner's dogs");

    try {
        int row = ownersTable->currentRow();
        if (row < 0) {
            showValidationError("Please select an owner to view their dogs");
            return;
        }

        if (! database || !database->isConnected()) {
            throw DatabaseConnectionException();
        }

        int ownerId = ownersTable->item(row, 0)->data(Qt::DisplayRole).toInt();
        QString ownerName = QString("%1 %2")
                .arg(ownersTable->item(row, 1)->text())
                .arg(ownersTable->item(row, 2)->text());

        auto dogs = database->searchDogsByOwner(ownerId);

        QDialog dialog(this);
        dialog.setWindowTitle(QString("Dogs owned by %1").arg(ownerName));
        dialog.setMinimumSize(700, 500);

        QVBoxLayout* layout = new QVBoxLayout(&dialog);
        layout->setContentsMargins(16, 16, 16, 16);
        layout->setSpacing(12);

        // Информация о владельце
        QLabel* headerLabel = new QLabel(
                QString("<h3>Dogs owned by %1</h3><p>Total: %2 dog(s)</p>")
                        .arg(ownerName)
                        .arg(dogs.size())
        );
        layout->addWidget(headerLabel);

        if (dogs.empty()) {
            QLabel* emptyLabel = new QLabel(
                    "<p style='color: gray; font-style: italic;'>"
                    "This owner has no registered dogs. </p>"
            );
            emptyLabel->setAlignment(Qt::AlignCenter);
            layout->addWidget(emptyLabel);
        } else {
            // Таблица собак
            QTableWidget* dogsTableView = new QTableWidget();
            dogsTableView->setColumnCount(4);
            dogsTableView->setHorizontalHeaderLabels({"Name", "Breed", "Awards Count", "Awards"});
            dogsTableView->setRowCount(static_cast<int>(dogs.size()));
            dogsTableView->setEditTriggers(QAbstractItemView:: NoEditTriggers);
            dogsTableView->setSelectionBehavior(QAbstractItemView::SelectRows);
            dogsTableView->setAlternatingRowColors(true);
            dogsTableView->horizontalHeader()->setStretchLastSection(true);
            dogsTableView->verticalHeader()->setVisible(false);

            for (size_t i = 0; i < dogs.size(); ++i) {
                const auto& dog = dogs[i];

                dogsTableView->setItem(static_cast<int>(i), 0,
                                       new QTableWidgetItem(QString::fromStdString(dog.name)));
                dogsTableView->setItem(static_cast<int>(i), 1,
                                       new QTableWidgetItem(QString::fromStdString(dog. breed)));

                // Количество наград
                QTableWidgetItem* countItem = new QTableWidgetItem();
                countItem->setData(Qt::DisplayRole, static_cast<int>(dog.awards.size()));
                if (dog.awards.size() > 0) {
                    countItem->setForeground(QColor("#4caf50"));
                    countItem->setFont(QFont(countItem->font().family(), -1, QFont:: Bold));
                }
                dogsTableView->setItem(static_cast<int>(i), 2, countItem);

                // Список наград
                QStringList awardsList;
                for (const auto& award : dog.awards) {
                    awardsList << QString("%1 (%2)")
                            .arg(QString::fromStdString(award.name))
                            .arg(QString::fromStdString(award. date));
                }
                QString awardsText = awardsList.isEmpty() ? "No awards" : awardsList.join("; ");
                dogsTableView->setItem(static_cast<int>(i), 3,
                                       new QTableWidgetItem(awardsText));
            }

            dogsTableView->resizeColumnsToContents();
            layout->addWidget(dogsTableView);

            // Двойной клик для просмотра деталей наград
            connect(dogsTableView, &QTableWidget::cellDoubleClicked, this,
                    [this, dogs, dogsTableView](int row, int) {
                        if (row >= 0 && row < static_cast<int>(dogs.size())) {
                            const auto& dog = dogs[row];
                            if (dog.awards. empty()) {
                                QMessageBox::information(this, "No Awards",
                                                         QString("'%1' has no awards yet.")
                                                                 .arg(QString::fromStdString(dog.name)));
                            } else {
                                showDogAwardsDialog(dog);
                            }
                        }
                    });

            QLabel* hintLabel = new QLabel(
                    "<small style='color: gray;'>Double-click on a dog to see detailed awards</small>"
            );
            layout->addWidget(hintLabel);
        }

        QDialogButtonBox* buttonBox = new QDialogButtonBox(QDialogButtonBox:: Close);
        connect(buttonBox, &QDialogButtonBox:: rejected, &dialog, &QDialog::reject);
        layout->addWidget(buttonBox);

        dialog.exec();

    } catch (const std::exception& e) {
        handleException(e, "View Dogs Error");
    }
}

void MainWindow::onOwnerDoubleClicked(int row, int column) {
    Q_UNUSED(column);

    if (row < 0 || row >= ownersTable->rowCount()) {
        return;
    }

    try {
        int ownerId = ownersTable->item(row, 0)->data(Qt::DisplayRole).toInt();
        QString firstName = ownersTable->item(row, 1)->text();
        QString lastName = ownersTable->item(row, 2)->text();
        QString phone = ownersTable->item(row, 3)->text();
        QString address = ownersTable->item(row, 4)->text();
        QString fullName = firstName + " " + lastName;

        // Загружаем данные ДО диалога
        std::vector<dog> dogs = database->getDogsByOwnerId(ownerId);

        QDialog dialog(this);
        dialog.setWindowTitle(QString("Dogs owned by %1").arg(fullName));
        dialog.setMinimumSize(550, 450);

        QVBoxLayout *layout = new QVBoxLayout(&dialog);
        layout->setSpacing(16);
        layout->setContentsMargins(20, 20, 20, 20);

        QLabel *infoLabel = new QLabel(QString(
                "<h2>%1</h2>"
                "<p><b>Phone:</b> %2</p>"
                "<p><b>Address:</b> %3</p>"
                "<p><b>Total Dogs:</b> %4</p>")
                                               .arg(fullName)
                                               .arg(phone)
                                               .arg(address)
                                               .arg(dogs.size()));
        infoLabel->setStyleSheet("padding: 16px; border-radius: 8px;");
        layout->addWidget(infoLabel);

        if (dogs.empty()) {
            QLabel *noDogsLabel = new QLabel("This owner has no registered dogs.");
            noDogsLabel->setAlignment(Qt::AlignCenter);
            noDogsLabel->setStyleSheet("color: gray; padding: 20px;");
            layout->addWidget(noDogsLabel);
        } else {
            QTableWidget *dogsListTable = new QTableWidget(&dialog);
            dogsListTable->setColumnCount(4);
            dogsListTable->setHorizontalHeaderLabels({"ID", "Name", "Breed", "Awards"});
            dogsListTable->setRowCount(static_cast<int>(dogs.size()));
            dogsListTable->horizontalHeader()->setStretchLastSection(true);
            dogsListTable->setSelectionBehavior(QAbstractItemView::SelectRows);
            dogsListTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
            dogsListTable->setAlternatingRowColors(true);
            dogsListTable->verticalHeader()->setVisible(false);
            dogsListTable->setShowGrid(false);

            for (size_t i = 0; i < dogs.size(); ++i) {
                const auto& dog = dogs[i];
                dogsListTable->setItem(static_cast<int>(i), 0,
                                       new QTableWidgetItem(QString::number(dog.id)));
                dogsListTable->setItem(static_cast<int>(i), 1,
                                       new QTableWidgetItem(QString::fromStdString(dog.name)));
                dogsListTable->setItem(static_cast<int>(i), 2,
                                       new QTableWidgetItem(QString::fromStdString(dog.breed)));
                dogsListTable->setItem(static_cast<int>(i), 3,
                                       new QTableWidgetItem(QString::number(dog.awards.size())));
            }
            dogsListTable->resizeColumnsToContents();
            layout->addWidget(dogsListTable);
        }

        QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox:: Ok, &dialog);
        connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        layout->addWidget(buttonBox);

        dialog.exec();

    } catch (const std::exception& e) {
        handleException(e, "owner Details Error");
    }
}

// ==================== JUDGES CRUD ====================

void MainWindow::addJudge() {
    LOG_DEBUG("Opening add judge dialog");

    try {
        if (! database || !database->isConnected()) {
            throw DatabaseConnectionException();
        }

        QStringList breedsList = getBreedsList();

        QDialog dialog(this);
        dialog.setWindowTitle("Add New judge");
        dialog.setMinimumSize(500, 550);

        QVBoxLayout *mainLayout = new QVBoxLayout(&dialog);
        mainLayout->setSpacing(15);
        mainLayout->setContentsMargins(20, 20, 20, 20);

        // === Основная информация ===
        QGroupBox *infoGroup = new QGroupBox("Personal Information", &dialog);
        QFormLayout *formLayout = new QFormLayout(infoGroup);
        formLayout->setSpacing(10);

        QLineEdit *firstNameEdit = new QLineEdit();
        firstNameEdit->setPlaceholderText("Enter first name.. .");
        firstNameEdit->setMaxLength(Validator::MAX_NAME_LENGTH);

        QLineEdit *lastNameEdit = new QLineEdit();
        lastNameEdit->setPlaceholderText("Enter last name...");
        lastNameEdit->setMaxLength(Validator:: MAX_SURNAME_LENGTH);

        QLineEdit *phoneEdit = new QLineEdit();
        phoneEdit->setPlaceholderText("+7-900-123-4567");
        phoneEdit->setMaxLength(Validator::MAX_PHONE_LENGTH);

        formLayout->addRow("First Name:", firstNameEdit);
        formLayout->addRow("Last Name:", lastNameEdit);
        formLayout->addRow("Phone:", phoneEdit);

        mainLayout->addWidget(infoGroup);

        // === Специализации с чекбоксами ===
        QGroupBox *specGroup = new QGroupBox("Specializations", &dialog);
        QVBoxLayout *specMainLayout = new QVBoxLayout(specGroup);

        // Скролл-область для чекбоксов
        QScrollArea *scrollArea = new QScrollArea();
        scrollArea->setWidgetResizable(true);
        scrollArea->setMinimumHeight(200);

        QWidget *scrollWidget = new QWidget();
        QVBoxLayout *checkboxLayout = new QVBoxLayout(scrollWidget);
        checkboxLayout->setSpacing(5);

        // Храним указатели на чекбоксы
        QList<QCheckBox*> checkboxes;

        for (const QString &breed : breedsList) {
            QCheckBox *cb = new QCheckBox(breed, scrollWidget);
            checkboxLayout->addWidget(cb);
            checkboxes.append(cb);
        }

        checkboxLayout->addStretch();
        scrollArea->setWidget(scrollWidget);
        specMainLayout->addWidget(scrollArea);

        // Добавление новой специализации
        QHBoxLayout *addSpecLayout = new QHBoxLayout();
        QLineEdit *newSpecEdit = new QLineEdit();
        newSpecEdit->setPlaceholderText("Add custom specialization...");
        QPushButton *addSpecBtn = new QPushButton("Add");
        addSpecBtn->setFixedWidth(80);

        addSpecLayout->addWidget(newSpecEdit);
        addSpecLayout->addWidget(addSpecBtn);
        specMainLayout->addLayout(addSpecLayout);

        // Добавление новой специализации по кнопке
        connect(addSpecBtn, &QPushButton:: clicked, [&checkboxes, checkboxLayout, newSpecEdit, scrollWidget]() {
            QString newSpec = newSpecEdit->text().trimmed();
            if (newSpec.isEmpty()) return;

            // Проверяем, нет ли уже такой
            for (QCheckBox *cb :  checkboxes) {
                if (cb->text().compare(newSpec, Qt::CaseInsensitive) == 0) {
                    cb->setChecked(true);
                    newSpecEdit->clear();
                    return;
                }
            }

            // Добавляем новый чекбокс
            QCheckBox *newCb = new QCheckBox(newSpec, scrollWidget);
            newCb->setChecked(true);

            // Вставляем перед stretch
            checkboxLayout->insertWidget(checkboxLayout->count() - 1, newCb);
            checkboxes.append(newCb);

            newSpecEdit->clear();
        });

        connect(newSpecEdit, &QLineEdit::returnPressed, addSpecBtn, &QPushButton::click);

        mainLayout->addWidget(specGroup);

        // === Кнопки ===
        QDialogButtonBox *buttonBox = new QDialogButtonBox(
                QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        mainLayout->addWidget(buttonBox);

        connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

        // === Обработка результата ===
        if (dialog.exec() == QDialog::Accepted) {
            QString firstName = firstNameEdit->text();
            QString lastName = lastNameEdit->text();
            QString phone = phoneEdit->text();

            // Собираем выбранные специализации
            std::vector<std:: string> specializations;
            for (QCheckBox *cb :  checkboxes) {
                if (cb->isChecked()) {
                    specializations.push_back(cb->text().toStdString());
                    LOG_DEBUG("Selected specialization: {}", cb->text().toStdString());
                }
            }

            LOG_DEBUG("Total specializations selected: {}", specializations.size());

            // Валидация
            auto firstNameResult = Validator::validatePersonName(firstName, "First name");
            if (!firstNameResult.isValid) {
                showValidationError(firstNameResult.errorMessage);
                return;
            }

            auto lastNameResult = Validator::validatePersonSurname(lastName, "Last name");
            if (!lastNameResult.isValid) {
                showValidationError(lastNameResult.errorMessage);
                return;
            }

            auto phoneResult = Validator::validatePhone(phone);
            if (!phoneResult.isValid) {
                showValidationError(phoneResult.errorMessage);
                return;
            }

            if (specializations.empty()) {
                showValidationError("Please select at least one specialization");
                return;
            }

            // Сохраняем в БД
            database->addJudge(
                    firstNameResult.formattedValue.toStdString(),
                    lastNameResult.formattedValue.toStdString(),
                    phoneResult.formattedValue.toStdString(),
                    specializations
            );

            LOG_INFO("judge '{} {}' added with {} specializations",
                     firstNameResult.formattedValue. toStdString(),
                     lastNameResult.formattedValue.toStdString(),
                     specializations.size());

            loadJudges();
            judgesTable->setSortingEnabled(false);
            scrollToLastRow(judgesTable);
            updateBreedsCache();

            showSuccess("Success",
                        QString("judge '%1 %2' has been added with %3 specialization(s)!")
                                .arg(firstNameResult. formattedValue)
                                .arg(lastNameResult. formattedValue)
                                .arg(specializations.size()));
        }

    } catch (const std::exception &e) {
        handleException(e, "Add judge Error");
    }
}

void MainWindow::editJudge() {
    LOG_DEBUG("Opening edit judge dialog");

    try {
        int row = judgesTable->currentRow();
        if (row < 0) {
            showValidationError("Please select a judge to edit");
            return;
        }

        if (!database || !database->isConnected()) {
            throw DatabaseConnectionException();
        }

        int judgeId = judgesTable->item(row, 0)->data(Qt::DisplayRole).toInt();
        judge judge = database->getJudgeById(judgeId);
        QStringList breedsList = getBreedsList();

        // Создаём набор текущих специализаций для быстрой проверки
        QSet<QString> currentSpecs;
        for (const auto &spec : judge.specializations) {
            currentSpecs.insert(QString::fromStdString(spec).toLower());
        }

        QDialog dialog(this);
        dialog.setWindowTitle("Edit judge");
        dialog.setMinimumSize(500, 550);

        QVBoxLayout *mainLayout = new QVBoxLayout(&dialog);
        mainLayout->setSpacing(15);
        mainLayout->setContentsMargins(20, 20, 20, 20);

        // === Основная информация ===
        QGroupBox *infoGroup = new QGroupBox("Personal Information", &dialog);
        QFormLayout *formLayout = new QFormLayout(infoGroup);
        formLayout->setSpacing(10);

        QLabel *idLabel = new QLabel(QString::number(judgeId));
        idLabel->setStyleSheet("color: gray; font-weight:  bold;");

        QLineEdit *firstNameEdit = new QLineEdit(QString::fromStdString(judge.firstName));
        firstNameEdit->setMaxLength(Validator::MAX_NAME_LENGTH);

        QLineEdit *lastNameEdit = new QLineEdit(QString::fromStdString(judge.lastName));
        lastNameEdit->setMaxLength(Validator::MAX_SURNAME_LENGTH);

        QLineEdit *phoneEdit = new QLineEdit(QString::fromStdString(judge.phone));
        phoneEdit->setMaxLength(Validator::MAX_PHONE_LENGTH);

        formLayout->addRow("ID:", idLabel);
        formLayout->addRow("First Name:", firstNameEdit);
        formLayout->addRow("Last Name:", lastNameEdit);
        formLayout->addRow("Phone:", phoneEdit);

        mainLayout->addWidget(infoGroup);

        // === Специализации ===
        QGroupBox *specGroup = new QGroupBox("Specializations", &dialog);
        QVBoxLayout *specMainLayout = new QVBoxLayout(specGroup);

        QScrollArea *scrollArea = new QScrollArea();
        scrollArea->setWidgetResizable(true);
        scrollArea->setMinimumHeight(200);

        QWidget *scrollWidget = new QWidget();
        QVBoxLayout *checkboxLayout = new QVBoxLayout(scrollWidget);
        checkboxLayout->setSpacing(5);

        QList<QCheckBox*> checkboxes;

        // Собираем все уникальные специализации
        QSet<QString> allSpecsSet;
        for (const QString &breed : breedsList) {
            allSpecsSet.insert(breed);
        }
        for (const auto &spec : judge.specializations) {
            allSpecsSet.insert(QString::fromStdString(spec));
        }

        QStringList allSpecs = allSpecsSet. values();
        allSpecs.sort(Qt::CaseInsensitive);

        for (const QString &spec : allSpecs) {
            QCheckBox *cb = new QCheckBox(spec, scrollWidget);
            // Отмечаем галочкой, если это специализация судьи
            cb->setChecked(currentSpecs.contains(spec. toLower()));
            checkboxLayout->addWidget(cb);
            checkboxes. append(cb);
        }

        checkboxLayout->addStretch();
        scrollArea->setWidget(scrollWidget);
        specMainLayout->addWidget(scrollArea);

        // Добавление новой специализации
        QHBoxLayout *addSpecLayout = new QHBoxLayout();
        QLineEdit *newSpecEdit = new QLineEdit();
        newSpecEdit->setPlaceholderText("Add custom specialization...");
        QPushButton *addSpecBtn = new QPushButton("Add");
        addSpecBtn->setFixedWidth(80);

        addSpecLayout->addWidget(newSpecEdit);
        addSpecLayout->addWidget(addSpecBtn);
        specMainLayout->addLayout(addSpecLayout);

        connect(addSpecBtn, &QPushButton:: clicked, [&checkboxes, checkboxLayout, newSpecEdit, scrollWidget]() {
            QString newSpec = newSpecEdit->text().trimmed();
            if (newSpec.isEmpty()) return;

            for (QCheckBox *cb : checkboxes) {
                if (cb->text().compare(newSpec, Qt::CaseInsensitive) == 0) {
                    cb->setChecked(true);
                    newSpecEdit->clear();
                    return;
                }
            }

            QCheckBox *newCb = new QCheckBox(newSpec, scrollWidget);
            newCb->setChecked(true);
            checkboxLayout->insertWidget(checkboxLayout->count() - 1, newCb);
            checkboxes.append(newCb);
            newSpecEdit->clear();
        });

        connect(newSpecEdit, &QLineEdit::returnPressed, addSpecBtn, &QPushButton::click);

        mainLayout->addWidget(specGroup);

        // === Кнопки ===
        QDialogButtonBox *buttonBox = new QDialogButtonBox(
                QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        mainLayout->addWidget(buttonBox);

        connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

        // === Обработка результата ===
        if (dialog.exec() == QDialog::Accepted) {
            QString firstName = firstNameEdit->text();
            QString lastName = lastNameEdit->text();
            QString phone = phoneEdit->text();

            std::vector<std:: string> specializations;
            for (QCheckBox *cb :  checkboxes) {
                if (cb->isChecked()) {
                    specializations.push_back(cb->text().toStdString());
                }
            }

            auto firstNameResult = Validator::validatePersonName(firstName, "First name");
            if (!firstNameResult. isValid) {
                showValidationError(firstNameResult. errorMessage);
                return;
            }

            auto lastNameResult = Validator:: validatePersonSurname(lastName, "Last name");
            if (!lastNameResult. isValid) {
                showValidationError(lastNameResult. errorMessage);
                return;
            }

            auto phoneResult = Validator::validatePhone(phone);
            if (!phoneResult.isValid) {
                showValidationError(phoneResult. errorMessage);
                return;
            }

            if (specializations.empty()) {
                showValidationError("Please select at least one specialization");
                return;
            }

            database->updateJudge(judgeId,
                                  firstNameResult.formattedValue.toStdString(),
                                  lastNameResult.formattedValue.toStdString(),
                                  phoneResult.formattedValue.toStdString(),
                                  specializations);

            LOG_INFO("judge ID {} updated with {} specializations", judgeId, specializations.size());
            loadJudges();
            updateBreedsCache();

            showSuccess("Success",
                        QString("judge '%1 %2' has been updated!")
                                .arg(firstNameResult. formattedValue)
                                .arg(lastNameResult. formattedValue));
        }

    } catch (const std::exception &e) {
        handleException(e, "Edit judge Error");
    }
}

void MainWindow::deleteJudge() {
    LOG_DEBUG("Deleting judge");

    try {
        int row = judgesTable->currentRow();
        if (row < 0) {
            showValidationError("Please select a judge to delete");
            return;
        }

        if (!database || !database->isConnected()) {
            throw DatabaseConnectionException();
        }

        int judgeId = judgesTable->item(row, 0)->data(Qt::DisplayRole).toInt();
        QString judgeName = judgesTable->item(row, 1)->text() + " " + judgesTable->item(row, 2)->text();

        QMessageBox msgBox(this);
        msgBox.setWindowTitle("Confirm Deletion");
        msgBox.setText(QString("Are you sure you want to delete judge '%1'?").arg(judgeName));
        msgBox. setInformativeText("This action cannot be undone.");
        msgBox.setIcon(QMessageBox:: Warning);
        msgBox.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
        msgBox.setDefaultButton(QMessageBox::No);

        if (msgBox.exec() == QMessageBox::Yes) {
            database->deleteJudge(judgeId);

            LOG_INFO("judge ID {} deleted successfully", judgeId);
            loadJudges();

            showSuccess("Success", QString("judge '%1' has been deleted. ").arg(judgeName));
        }

    } catch (const DependencyException& e) {
        QMessageBox:: warning(this, "Cannot Delete",
                              QString("Cannot delete this judge because they have associated awards.\n\n"
                                      "Please delete the awards first.\n\n"
                                      "Details: %1").arg(e.what()));
    } catch (const std::exception& e) {
        handleException(e, "Delete judge Error");
    }
}

// ==================== AWARDS CRUD ====================

void MainWindow::addAward() {
    LOG_DEBUG("Opening add award dialog");

    try {
        if (! database || !database->isConnected()) {
            throw DatabaseConnectionException();
        }

        auto dogs = database->getAllDogs();
        auto judges = database->getAllJudges();

        if (dogs. empty()) {
            showValidationError("Please add at least one dog before adding an award");
            return;
        }
        if (judges.empty()) {
            showValidationError("Please add at least one judge before adding an award");
            return;
        }

        QDialog dialog(this);
        dialog.setWindowTitle("Add New award");
        dialog.setMinimumWidth(450);

        QVBoxLayout* mainLayout = new QVBoxLayout(&dialog);
        mainLayout->setSpacing(15);
        mainLayout->setContentsMargins(20, 20, 20, 20);

        QFormLayout* formLayout = new QFormLayout();
        formLayout->setSpacing(12);

        // Название награды с автодополнением
        QStringList awardSuggestions = {
                "Best in Show", "Best of Breed", "Best of Group",
                "Best Puppy", "Best Junior", "Best Veteran",
                "CACIB", "CAC", "R. CACIB", "R.CAC",
                "Champion of Champions", "Grand Champion",
                "Лучший представитель породы", "Лучший в группе",
                "Лучший щенок", "Лучший юниор", "Лучший ветеран",
                "Чемпион России", "Гранд Чемпион", "Юный Чемпион"
        };
        QLineEdit* nameEdit = createLineEditWithCompleter(awardSuggestions, "Enter award name.. .", &dialog);
        nameEdit->setMaxLength(100);

        // Дата с возможностью ручного ввода
        QDateEdit* dateEdit = new QDateEdit();
        dateEdit->setCalendarPopup(true);
        dateEdit->setDate(QDate::currentDate());
        dateEdit->setDisplayFormat("yyyy-MM-dd");
        dateEdit->setMinimumDate(QDate(2000, 1, 1));
        dateEdit->setMaximumDate(QDate:: currentDate().addYears(1));

        // Разрешаем ручной ввод даты
        dateEdit->setButtonSymbols(QAbstractSpinBox:: UpDownArrows);
        dateEdit->setCorrectionMode(QAbstractSpinBox:: CorrectToNearestValue);
        dateEdit->setWrapping(false);

        // Собака
        QComboBox* dogCombo = new QComboBox();
        QStringList dogNames;
        for (const auto& dog : dogs) {
            QString displayName = QString("%1 (%2)")
                    .arg(QString::fromStdString(dog. name))
                    .arg(QString::fromStdString(dog.breed));
            dogCombo->addItem(displayName, dog. id);
            dogNames << displayName;
        }
        dogCombo->setEditable(true);
        dogCombo->setInsertPolicy(QComboBox::NoInsert);
        dogCombo->completer()->setCaseSensitivity(Qt::CaseInsensitive);
        dogCombo->completer()->setFilterMode(Qt::MatchContains);

        // Судья
        QComboBox* judgeCombo = new QComboBox();
        QStringList judgeNames;
        for (const auto& judge : judges) {
            QString displayName = QString("%1 %2")
                    .arg(QString::fromStdString(judge.firstName))
                    .arg(QString::fromStdString(judge. lastName));
            judgeCombo->addItem(displayName, judge.id);
            judgeNames << displayName;
        }
        judgeCombo->setEditable(true);
        judgeCombo->setInsertPolicy(QComboBox::NoInsert);
        judgeCombo->completer()->setCaseSensitivity(Qt::CaseInsensitive);
        judgeCombo->completer()->setFilterMode(Qt::MatchContains);

        formLayout->addRow("award Name:", nameEdit);
        formLayout->addRow("Date:", dateEdit);
        formLayout->addRow("dog:", dogCombo);
        formLayout->addRow("judge:", judgeCombo);

        mainLayout->addLayout(formLayout);

        // Подсказка
        QLabel* hintLabel = new QLabel(
                "<small style='color: gray;'>"
                "You can type to search in dropdowns.  Date can be entered manually (YYYY-MM-DD)."
                "</small>"
        );
        hintLabel->setWordWrap(true);
        mainLayout->addWidget(hintLabel);

        QDialogButtonBox* buttonBox = new QDialogButtonBox(
                QDialogButtonBox::Ok | QDialogButtonBox:: Cancel);
        mainLayout->addWidget(buttonBox);

        connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog:: accept);
        connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog:: reject);

        if (dialog.exec() == QDialog:: Accepted) {
            QString name = nameEdit->text().trimmed();

            if (name. isEmpty()) {
                showValidationError("award name cannot be empty");
                return;
            }

            // Проверяем, что выбрана собака
            int dogIndex = dogCombo->currentIndex();
            if (dogIndex < 0) {
                showValidationError("Please select a dog");
                return;
            }

            // Проверяем, что выбран судья
            int judgeIndex = judgeCombo->currentIndex();
            if (judgeIndex < 0) {
                showValidationError("Please select a judge");
                return;
            }

            int dogId = dogCombo->currentData().toInt();
            int judgeId = judgeCombo->currentData().toInt();
            QString date = dateEdit->date().toString("yyyy-MM-dd");

            database->addAward(name. toStdString(), date.toStdString(), judgeId, dogId);

            LOG_INFO("award '{}' added successfully", name. toStdString());
            loadAwards();
            awardsTable->setSortingEnabled(false);
            loadDogs(); // Обновляем счётчик наград
            scrollToLastRow(awardsTable);

            showSuccess("Success", QString("award '%1' has been added! ").arg(name));
        }

    } catch (const std::exception& e) {
        handleException(e, "Add award Error");
    }
}

void MainWindow::editAward() {
    LOG_DEBUG("Opening edit award dialog");

    try {
        int row = awardsTable->currentRow();
        if (row < 0) {
            showValidationError("Please select an award to edit");
            return;
        }

        if (!database || !database->isConnected()) {
            throw DatabaseConnectionException();
        }

        int awardId = awardsTable->item(row, 0)->data(Qt::DisplayRole).toInt();

        // Load all data before dialog
        Award award = database->getAwardById(awardId);
        std::vector<Dog> dogs = database->getAllDogs();
        std::vector<Judge> judges = database->getAllJudges();

        QDialog dialog(this);
        dialog.setWindowTitle("Edit Award");
        dialog.setMinimumWidth(450);

        QFormLayout form(&dialog);
        form.setSpacing(12);
        form.setContentsMargins(20, 20, 20, 20);

        QLabel *idLabel = new QLabel(QString::number(awardId), &dialog);
        idLabel->setStyleSheet("color: gray;");

        QLineEdit *nameEdit = new QLineEdit(QString::fromStdString(award.name), &dialog);
        nameEdit->setMaxLength(Validator::MAX_AWARD_NAME_LENGTH);

        QDateEdit *dateEdit = new QDateEdit(&dialog);
        dateEdit->setCalendarPopup(true);
        dateEdit->setDisplayFormat("yyyy-MM-dd");
        dateEdit->setDate(QDate::fromString(QString::fromStdString(award.date), "yyyy-MM-dd"));
        dateEdit->setMaximumDate(QDate::currentDate());

        // Dog with autocomplete
        auto dogSearch = createDogSearchField(&dialog);
        QLineEdit* dogEdit = dogSearch.lineEdit;
        QMap<QString, int> dogMap = dogSearch.dogMap;

        // Set current dog
        for (auto it = dogMap.begin(); it != dogMap.end(); ++it) {
            if (it.value() == award.dogId) {
                dogEdit->setText(it.key());
                break;
            }
        }

        // Judge with autocomplete
        auto judgeSearch = createJudgeSearchField(&dialog);
        QLineEdit* judgeEdit = judgeSearch.lineEdit;
        QMap<QString, int> judgeMap = judgeSearch.judgeMap;

        // Set current judge
        for (auto it = judgeMap.begin(); it != judgeMap.end(); ++it) {
            if (it.value() == award.judgeId) {
                judgeEdit->setText(it.key());
                break;
            }
        }

        form.addRow("ID:", idLabel);
        form.addRow("Award Name:", nameEdit);
        form.addRow("Date:", dateEdit);
        form.addRow("Dog:", dogEdit);
        form.addRow("Judge:", judgeEdit);

        QDialogButtonBox buttonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel,
                                   Qt::Horizontal, &dialog);
        form.addRow(&buttonBox);

        connect(&buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        connect(&buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

        if (dialog.exec() == QDialog::Accepted) {
            QString name = nameEdit->text();
            QString date = dateEdit->date().toString("yyyy-MM-dd");
            QString dogText = dogEdit->text().trimmed();
            QString judgeText = judgeEdit->text().trimmed();

            auto nameResult = Validator::validateAwardName(name);
            if (!nameResult.isValid) {
                showValidationError(nameResult.errorMessage);
                return;
            }

            auto dateResult = Validator::validateDate(date);
            if (!dateResult.isValid) {
                showValidationError(dateResult.errorMessage);
                return;
            }

            if (dogText.isEmpty()) {
                showValidationError("Please select a dog");
                return;
            }

            if (judgeText.isEmpty()) {
                showValidationError("Please select a judge");
                return;
            }

            // Find dog ID from map
            int dogId = 0;
            if (dogMap.contains(dogText)) {
                dogId = dogMap[dogText];
            } else {
                // Try to find partial match
                bool found = false;
                for (auto it = dogMap.begin(); it != dogMap.end(); ++it) {
                    if (it.key().contains(dogText, Qt::CaseInsensitive)) {
                        dogId = it.value();
                        found = true;
                        break;
                    }
                }
                if (!found) {
                    showValidationError("Please select a valid dog from the list");
                    return;
                }
            }

            // Find judge ID from map
            int judgeId = 0;
            if (judgeMap.contains(judgeText)) {
                judgeId = judgeMap[judgeText];
            } else {
                // Try to find partial match
                bool found = false;
                for (auto it = judgeMap.begin(); it != judgeMap.end(); ++it) {
                    if (it.key().contains(judgeText, Qt::CaseInsensitive)) {
                        judgeId = it.value();
                        found = true;
                        break;
                    }
                }
                if (!found) {
                    showValidationError("Please select a valid judge from the list");
                    return;
                }
            }

            database->updateAward(awardId,
                                  nameResult.formattedValue.toStdString(),
                                  date.toStdString(),
                                  judgeId,
                                  dogId
            );

            LOG_INFO("Award ID {} updated successfully", awardId);
            loadAwards();
            loadDogs();

            showSuccess("Success",
                        QString("Award '%1' has been updated successfully!").arg(nameResult.formattedValue));
        }

    } catch (const JudgeSpecializationException& e) {
        QMessageBox::warning(this, "Specialization Error",
                             QString("Cannot update award: %1\n\n"
                                     "The selected judge cannot evaluate this breed.").arg(e.what()));
    } catch (const std::exception& e) {
        handleException(e, "Edit Award Error");
    }
}

void MainWindow::deleteAward() {
    LOG_DEBUG("Deleting award");

    try {
        int row = awardsTable->currentRow();
        if (row < 0) {
            showValidationError("Please select an award to delete");
            return;
        }

        if (! database || !database->isConnected()) {
            throw DatabaseConnectionException();
        }

        int awardId = awardsTable->item(row, 0)->data(Qt::DisplayRole).toInt();
        QString awardName = awardsTable->item(row, 1)->text();
        QString dogName = awardsTable->item(row, 3)->text();

        QMessageBox msgBox(this);
        msgBox.setWindowTitle("Confirm Deletion");
        msgBox.setText(QString("Are you sure you want to delete award '%1'?").arg(awardName));
        msgBox.setInformativeText(QString("This award belongs to dog '%1'.\nThis action cannot be undone.").arg(dogName));
        msgBox.setIcon(QMessageBox::Warning);
        msgBox.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
        msgBox.setDefaultButton(QMessageBox::No);

        if (msgBox.exec() == QMessageBox::Yes) {
            database->deleteAward(awardId);

            LOG_INFO("award ID {} deleted successfully", awardId);
            loadAwards();
            loadDogs();

            showSuccess("Success", QString("award '%1' has been deleted. ").arg(awardName));
        }

    } catch (const std::exception& e) {
        handleException(e, "Delete award Error");
    }
}

// ==================== LOAD DATA METHODS ====================

void MainWindow::loadDogs() {
    LOG_DEBUG("Loading dogs from database");

    try {
        if (! database || !database->isConnected()) {
            throw DatabaseConnectionException();
        }

        // Сохраняем состояние таблицы
        int scrollPos = 0, selectedRow = -1;
        saveTableState(dogsTable, scrollPos, selectedRow);

        originalDogs = database->getAllDogs();
        dogsSortState. clear();

        reloadDogsTable();

        // Восстанавливаем состояние
        restoreTableState(dogsTable, scrollPos, selectedRow);

        LOG_INFO("Loaded {} dogs from database", originalDogs.size());
        statusBar()->showMessage(QString("Loaded %1 dogs").arg(originalDogs. size()), 3000);

    } catch (const std::exception& e) {
        handleException(e, "Load Dogs Error");
    }
}

void MainWindow:: loadOwners() {
    LOG_DEBUG("Loading owners from database");

    try {
        if (!database || !database->isConnected()) {
            throw DatabaseConnectionException();
        }

        // Сохраняем состояние таблицы
        int scrollPos = 0, selectedRow = -1;
        saveTableState(ownersTable, scrollPos, selectedRow);

        originalOwners = database->getAllOwners();
        ownersSortState. clear();

        reloadOwnersTable();

        // Восстанавливаем состояние
        restoreTableState(ownersTable, scrollPos, selectedRow);

        statusBar()->showMessage(QString("Loaded %1 owners").arg(originalOwners. size()), 3000);
        LOG_INFO("Loaded {} owners from database", originalOwners.size());

    } catch (const std::exception& e) {
        handleException(e, "Load Owners Error");
    }
}

void MainWindow:: loadJudges() {
    LOG_DEBUG("Loading judges from database");

    try {
        if (! database || !database->isConnected()) {
            throw DatabaseConnectionException();
        }

        // Сохраняем состояние таблицы
        int scrollPos = 0, selectedRow = -1;
        saveTableState(judgesTable, scrollPos, selectedRow);

        originalJudges = database->getAllJudges();
        judgesSortState.clear();

        reloadJudgesTable();

        // Восстанавливаем состояние
        restoreTableState(judgesTable, scrollPos, selectedRow);

        statusBar()->showMessage(QString("Loaded %1 judges").arg(originalJudges.size()), 3000);
        LOG_INFO("Loaded {} judges from database", originalJudges.size());

    } catch (const std::exception& e) {
        handleException(e, "Load Judges Error");
    }
}

void MainWindow::loadAwards() {
    LOG_DEBUG("Loading awards from database");

    try {
        if (!database || !database->isConnected()) {
            throw DatabaseConnectionException();
        }

        // Сохраняем состояние таблицы
        int scrollPos = 0, selectedRow = -1;
        saveTableState(awardsTable, scrollPos, selectedRow);

        originalAwards = database->getAllAwards();
        awardsSortState.clear();

        reloadAwardsTable();

        // Восстанавливаем состояние
        restoreTableState(awardsTable, scrollPos, selectedRow);

        statusBar()->showMessage(QString("Loaded %1 awards").arg(originalAwards.size()), 3000);
        LOG_INFO("Loaded {} awards from database", originalAwards. size());

    } catch (const std:: exception& e) {
        handleException(e, "Load Awards Error");
    }
}

void MainWindow::refreshAllData() {
    LOG_DEBUG("Refreshing all data");

    originalDogs.clear();
    originalOwners.clear();
    originalJudges. clear();
    originalAwards.clear();

    dogsSortState.clear();
    ownersSortState.clear();
    judgesSortState.clear();
    awardsSortState. clear();

    updateBreedsCache();

    loadDogs();
    loadOwners();
    loadJudges();
    loadAwards();

    // Выравниваем столбцы после загрузки данных
    QTimer::singleShot(10, this, [this]() {
        adjustColumnWidths(dogsTable);
        adjustColumnWidths(ownersTable);
        adjustColumnWidths(judgesTable);
        adjustColumnWidths(awardsTable);
    });

    statusBar()->showMessage("All data refreshed", 3000);
}

void MainWindow::onFilterAwardsToggled(bool checked) {
    LOG_DEBUG("Filter awards toggled:  {}", checked);
    showOnlyWithAwards = checked;
    reloadDogsTable();  // Перезагружаем с фильтрацией и градиентом
}

// ==================== SEARCH ====================

void MainWindow::searchData() {
    LOG_DEBUG("Performing search");

    try {
        if (! database || !database->isConnected()) {
            throw DatabaseConnectionException();
        }

        int searchType = searchTypeComboBox->currentIndex();
        lastSearchType = searchType; // Store the search type for later use
        QString searchParam;
        int ownerId = 0;

        switch (searchType) {
            case 0: // Dogs by breed
            {
                QDialog dialog(this);
                dialog.setWindowTitle("Search Dogs by Breed");
                dialog.setMinimumWidth(350);

                QVBoxLayout *layout = new QVBoxLayout(&dialog);
                QLabel *label = new QLabel("Enter or select breed:");
                
                // Use the same sophisticated autocomplete as in add/edit dialogs
                QLineEdit *edit = createLineEditWithCompleter(
                    getBreedsList(),
                    "Start typing...",
                    &dialog
                );

                QDialogButtonBox *buttons = new QDialogButtonBox(
                        QDialogButtonBox::Ok | QDialogButtonBox::Cancel);

                layout->addWidget(label);
                layout->addWidget(edit);
                layout->addWidget(buttons);

                connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
                connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

                if (dialog.exec() != QDialog::Accepted || edit->text().trimmed().isEmpty()) {
                    return;
                }
                searchParam = edit->text().trimmed();
                break;
            }
            case 1: // Dogs by owner
            {
                auto owners = database->getAllOwners();

                if (owners.empty()) {
                    QMessageBox::information(this, "No Owners",
                                             "No owners found in the database. Please add owners first.");
                    return;
                }

                QDialog dialog(this);
                dialog.setWindowTitle("Search Dogs by Owner");
                dialog.setMinimumWidth(400);

                QVBoxLayout *layout = new QVBoxLayout(&dialog);
                layout->setSpacing(12);
                layout->setContentsMargins(20, 20, 20, 20);

                QLabel *label = new QLabel("Enter owner name:");
                QLineEdit *edit = new QLineEdit(&dialog);
                edit->setPlaceholderText("Start typing owner name...");

                QStringList ownerNames;
                QMap<QString, int> ownerMap;

                for (const auto& owner : owners) {
                    QString fullName = QString("%1 %2")
                            .arg(QString::fromStdString(owner.firstName))
                            .arg(QString::fromStdString(owner.lastName));
                    ownerNames << fullName;
                    ownerMap[fullName] = owner.id;

                    QString firstName = QString::fromStdString(owner.firstName);
                    QString lastName = QString::fromStdString(owner.lastName);
                    if (!ownerNames.contains(firstName)) {
                        ownerNames << firstName;
                    }
                    if (!ownerNames.contains(lastName)) {
                        ownerNames << lastName;
                    }
                }

                QCompleter *completer = new QCompleter(ownerNames, &dialog);
                completer->setCaseSensitivity(Qt::CaseInsensitive);
                completer->setFilterMode(Qt::MatchContains);
                completer->setCompletionMode(QCompleter::PopupCompletion);
                completer->setMaxVisibleItems(10);

                // НОВАЯ СТИЛИЗАЦИЯ
                QAbstractItemView* popup = completer->popup();
                QString popupStyle =
                        "QListView {"
                        "   background-color: #1a1a1a;"
                        "   color: #ffffff;"
                        "   border: 1px solid #3a3a3a;"
                        "   outline: none;"
                        "   padding: 0px;"
                        "}"
                        "QListView::item {"
                        "   padding: 4px 8px;"
                        "   color: #ffffff;"
                        "   min-height: 20px;"
                        "}"
                        "QListView::item:hover {"
                        "   background-color: #2a2a2a;"
                        "}"
                        "QListView::item:selected {"
                        "   background-color: #3a3a3a;"
                        "   color: #ffffff;"
                        "}"
                        "QScrollBar:vertical {"
                        "   background-color: #1a1a1a;"
                        "   width: 12px;"
                        "   border: none;"
                        "}"
                        "QScrollBar::handle:vertical {"
                        "   background-color: #4a4a4a;"
                        "   min-height: 20px;"
                        "}"
                        "QScrollBar::handle:vertical:hover {"
                        "   background-color: #5a5a5a;"
                        "}";
                popup->setStyleSheet(popupStyle);

                edit->setCompleter(completer);

                QDialogButtonBox *buttons = new QDialogButtonBox(
                        QDialogButtonBox::Ok | QDialogButtonBox::Cancel);

                layout->addWidget(label);
                layout->addWidget(edit);
                layout->addWidget(buttons);

                connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
                connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

                if (dialog.exec() != QDialog::Accepted || edit->text().trimmed().isEmpty()) {
                    return;
                }

                QString selectedName = edit->text().trimmed();

                if (ownerMap.contains(selectedName)) {
                    ownerId = ownerMap[selectedName];
                } else {
                    bool found = false;
                    for (auto it = ownerMap.begin(); it != ownerMap.end(); ++it) {
                        if (it.key().contains(selectedName, Qt::CaseInsensitive)) {
                            ownerId = it.value();
                            found = true;
                            break;
                        }
                    }
                    if (!found || ownerId == 0) {
                        QMessageBox::warning(this, "Owner Not Found",
                                             QString("Owner '%1' not found. Please select from the list.").arg(selectedName));
                        return;
                    }
                }
                break;
            }
            case 2: // Judges by specialization
            {
                QDialog dialog(this);
                dialog.setWindowTitle("Search Judges by Specialization");
                dialog.setMinimumWidth(350);

                QVBoxLayout *layout = new QVBoxLayout(&dialog);
                QLabel *label = new QLabel("Enter breed (specialization):");
                
                // Use the same sophisticated autocomplete as in add/edit dialogs
                QLineEdit *edit = createLineEditWithCompleter(
                    getBreedsList(),
                    "Start typing breed...",
                    &dialog
                );

                QDialogButtonBox *buttons = new QDialogButtonBox(
                        QDialogButtonBox::Ok | QDialogButtonBox:: Cancel);

                layout->addWidget(label);
                layout->addWidget(edit);
                layout->addWidget(buttons);

                connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
                connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog:: reject);

                if (dialog.exec() != QDialog:: Accepted || edit->text().trimmed().isEmpty()) {
                    return;
                }
                searchParam = edit->text().trimmed();
                break;
            }
            case 3: // Judges by name
            {
                QDialog dialog(this);
                dialog.setWindowTitle("Search Judges by Name");
                dialog.setMinimumWidth(350);

                QVBoxLayout *layout = new QVBoxLayout(&dialog);
                QLabel *label = new QLabel("Enter judge name:");
                QLineEdit *edit = new QLineEdit(&dialog);
                edit->setPlaceholderText("Start typing judge name...");

                QStringList judgeNames;
                auto judges = database->getAllJudges();
                for (const auto& judge : judges) {
                    judgeNames << QString("%1 %2")
                            .arg(QString::fromStdString(judge.firstName))
                            .arg(QString::fromStdString(judge.lastName));
                    judgeNames << QString::fromStdString(judge.firstName);
                    judgeNames << QString::fromStdString(judge.lastName);
                }
                judgeNames.removeDuplicates();

                QCompleter *completer = new QCompleter(judgeNames, &dialog);
                completer->setCaseSensitivity(Qt::CaseInsensitive);
                completer->setFilterMode(Qt::MatchContains);
                completer->setCompletionMode(QCompleter::PopupCompletion);

                // НОВАЯ СТИЛИЗАЦИЯ
                QAbstractItemView* popup = completer->popup();
                QString popupStyle =
                        "QListView {"
                        "   background-color: #1a1a1a;"
                        "   color: #ffffff;"
                        "   border: 1px solid #3a3a3a;"
                        "   outline: none;"
                        "   padding: 0px;"
                        "}"
                        "QListView::item {"
                        "   padding: 4px 8px;"
                        "   color: #ffffff;"
                        "   min-height: 20px;"
                        "}"
                        "QListView::item:hover {"
                        "   background-color: #2a2a2a;"
                        "}"
                        "QListView::item:selected {"
                        "   background-color: #3a3a3a;"
                        "   color: #ffffff;"
                        "}"
                        "QScrollBar:vertical {"
                        "   background-color: #1a1a1a;"
                        "   width: 12px;"
                        "   border: none;"
                        "}"
                        "QScrollBar::handle:vertical {"
                        "   background-color: #4a4a4a;"
                        "   min-height: 20px;"
                        "}"
                        "QScrollBar::handle:vertical:hover {"
                        "   background-color: #5a5a5a;"
                        "}";
                popup->setStyleSheet(popupStyle);

                edit->setCompleter(completer);

                QDialogButtonBox *buttons = new QDialogButtonBox(
                        QDialogButtonBox::Ok | QDialogButtonBox::Cancel);

                layout->addWidget(label);
                layout->addWidget(edit);
                layout->addWidget(buttons);

                connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
                connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

                if (dialog.exec() != QDialog::Accepted || edit->text().trimmed().isEmpty()) {
                    return;
                }
                searchParam = edit->text().trimmed();
                break;
            }
            case 4: // Dogs with awards
                // Не требует параметра
                break;
            case 5: // Owners by dog breed
            {
                QDialog dialog(this);
                dialog.setWindowTitle("Search Owners by dog Breed");
                dialog. setMinimumWidth(350);

                QVBoxLayout *layout = new QVBoxLayout(&dialog);
                QLabel *label = new QLabel("Enter breed:");
                
                // Use the same sophisticated autocomplete as in add/edit dialogs
                QLineEdit *edit = createLineEditWithCompleter(
                    getBreedsList(),
                    "Start typing breed...",
                    &dialog
                );

                QDialogButtonBox *buttons = new QDialogButtonBox(
                        QDialogButtonBox::Ok | QDialogButtonBox:: Cancel);

                layout->addWidget(label);
                layout->addWidget(edit);
                layout->addWidget(buttons);

                connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
                connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog:: reject);

                if (dialog.exec() != QDialog:: Accepted || edit->text().trimmed().isEmpty()) {
                    return;
                }
                searchParam = edit->text().trimmed();
                break;
            }
            default:
                return;
        }

        // Выполняем поиск
        searchResultsTable->clearContents();
        searchResultsTable->setRowCount(0);

        switch (searchType) {
            case 0: // Dogs by breed
            {
                auto dogs = database->searchDogsByBreed(searchParam.toStdString());
                searchResultsTable->setColumnCount(4);
                searchResultsTable->setHorizontalHeaderLabels({"ID", "Name", "Breed", "owner"});
                searchResultsTable->setRowCount(static_cast<int>(dogs.size()));

                for (size_t i = 0; i < dogs.size(); ++i) {
                    const auto& dog = dogs[i];
                    QTableWidgetItem* idItem = new QTableWidgetItem();
                    idItem->setData(Qt:: DisplayRole, dog. id);
                    searchResultsTable->setItem(static_cast<int>(i), 0, idItem);
                    searchResultsTable->setItem(static_cast<int>(i), 1,
                                                new QTableWidgetItem(QString:: fromStdString(dog.name)));
                    searchResultsTable->setItem(static_cast<int>(i), 2,
                                                new QTableWidgetItem(QString::fromStdString(dog. breed)));
                    searchResultsTable->setItem(static_cast<int>(i), 3,
                                                new QTableWidgetItem(QString::fromStdString(dog.ownerName)));
                }
                statusBar()->showMessage(QString("Found %1 dogs of breed '%2'")
                                                 .arg(dogs. size()).arg(searchParam), 3000);
                break;
            }
            case 1: // Dogs by owner
            {
                auto dogs = database->searchDogsByOwner(ownerId);
                searchResultsTable->setColumnCount(4);
                searchResultsTable->setHorizontalHeaderLabels({"ID", "Name", "Breed", "Awards"});
                searchResultsTable->setRowCount(static_cast<int>(dogs.size()));

                for (size_t i = 0; i < dogs.size(); ++i) {
                    const auto& dog = dogs[i];
                    QTableWidgetItem* idItem = new QTableWidgetItem();
                    idItem->setData(Qt::DisplayRole, dog.id);
                    searchResultsTable->setItem(static_cast<int>(i), 0, idItem);
                    searchResultsTable->setItem(static_cast<int>(i), 1,
                                                new QTableWidgetItem(QString::fromStdString(dog. name)));
                    searchResultsTable->setItem(static_cast<int>(i), 2,
                                                new QTableWidgetItem(QString::fromStdString(dog.breed)));
                    QTableWidgetItem* awardsItem = new QTableWidgetItem();
                    awardsItem->setData(Qt::DisplayRole, static_cast<int>(dog.awards.size()));
                    searchResultsTable->setItem(static_cast<int>(i), 3, awardsItem);
                }
                statusBar()->showMessage(QString("Found %1 dogs for selected owner").arg(dogs.size()), 3000);
                break;
            }
            case 2: // Judges by specialization
            {
                auto judges = database->searchJudgesBySpecialization(searchParam.toStdString());
                searchResultsTable->setColumnCount(4);
                searchResultsTable->setHorizontalHeaderLabels({"ID", "First Name", "Last Name", "Phone"});
                searchResultsTable->setRowCount(static_cast<int>(judges.size()));

                for (size_t i = 0; i < judges.size(); ++i) {
                    const auto& judge = judges[i];
                    QTableWidgetItem* idItem = new QTableWidgetItem();
                    idItem->setData(Qt:: DisplayRole, judge. id);
                    searchResultsTable->setItem(static_cast<int>(i), 0, idItem);
                    searchResultsTable->setItem(static_cast<int>(i), 1,
                                                new QTableWidgetItem(QString::fromStdString(judge.firstName)));
                    searchResultsTable->setItem(static_cast<int>(i), 2,
                                                new QTableWidgetItem(QString::fromStdString(judge.lastName)));
                    searchResultsTable->setItem(static_cast<int>(i), 3,
                                                new QTableWidgetItem(QString::fromStdString(judge.phone)));
                }
                statusBar()->showMessage(QString("Found %1 judges for breed '%2'")
                                                 .arg(judges.size()).arg(searchParam), 3000);
                break;
            }
            case 3: // Judges by name
            {
                auto judges = database->searchJudgesByName(searchParam.toStdString());
                searchResultsTable->setColumnCount(5);
                searchResultsTable->setHorizontalHeaderLabels({"ID", "First Name", "Last Name", "Phone", "Specializations"});
                searchResultsTable->setRowCount(static_cast<int>(judges.size()));

                for (size_t i = 0; i < judges.size(); ++i) {
                    const auto& judge = judges[i];
                    QTableWidgetItem* idItem = new QTableWidgetItem();
                    idItem->setData(Qt::DisplayRole, judge.id);
                    searchResultsTable->setItem(static_cast<int>(i), 0, idItem);
                    searchResultsTable->setItem(static_cast<int>(i), 1,
                                                new QTableWidgetItem(QString::fromStdString(judge. firstName)));
                    searchResultsTable->setItem(static_cast<int>(i), 2,
                                                new QTableWidgetItem(QString::fromStdString(judge.lastName)));
                    searchResultsTable->setItem(static_cast<int>(i), 3,
                                                new QTableWidgetItem(QString::fromStdString(judge.phone)));

                    QStringList specs;
                    for (const auto& spec : judge.specializations) {
                        specs << QString::fromStdString(spec);
                    }
                    searchResultsTable->setItem(static_cast<int>(i), 4,
                                                new QTableWidgetItem(specs.join(", ")));
                }
                statusBar()->showMessage(QString("Found %1 judges matching '%2'")
                                                 .arg(judges.size()).arg(searchParam), 3000);
                break;
            }
            case 4: // Dogs with awards
            {
                auto dogs = database->getDogsWithAwards();
                searchResultsTable->setColumnCount(5);
                searchResultsTable->setHorizontalHeaderLabels({"ID", "Name", "Breed", "owner", "Awards"});
                searchResultsTable->setRowCount(static_cast<int>(dogs.size()));

                int maxAwards = 0;
                for (const auto& dog :  dogs) {
                    maxAwards = std:: max(maxAwards, static_cast<int>(dog.awards.size()));
                }

                for (size_t i = 0; i < dogs.size(); ++i) {
                    const auto& dog = dogs[i];
                    QTableWidgetItem* idItem = new QTableWidgetItem();
                    idItem->setData(Qt:: DisplayRole, dog. id);
                    searchResultsTable->setItem(static_cast<int>(i), 0, idItem);
                    searchResultsTable->setItem(static_cast<int>(i), 1,
                                                new QTableWidgetItem(QString::fromStdString(dog.name)));
                    searchResultsTable->setItem(static_cast<int>(i), 2,
                                                new QTableWidgetItem(QString::fromStdString(dog.breed)));
                    searchResultsTable->setItem(static_cast<int>(i), 3,
                                                new QTableWidgetItem(QString::fromStdString(dog.ownerName)));

                    QTableWidgetItem* awardsItem = new QTableWidgetItem();
                    int awardsCount = static_cast<int>(dog.awards.size());
                    awardsItem->setData(Qt::DisplayRole, awardsCount);
                    awardsItem->setForeground(getAwardColor(awardsCount, maxAwards));
                    awardsItem->setFont(QFont(awardsItem->font().family(), -1, QFont:: Bold));
                    searchResultsTable->setItem(static_cast<int>(i), 4, awardsItem);
                }
                statusBar()->showMessage(QString("Found %1 dogs with awards").arg(dogs.size()), 3000);
                break;
            }
            case 5: // Owners by dog breed
            {
                auto owners = database->searchOwnersByDogBreed(searchParam.toStdString());
                searchResultsTable->setColumnCount(4);
                searchResultsTable->setHorizontalHeaderLabels({"ID", "First Name", "Last Name", "Phone"});
                searchResultsTable->setRowCount(static_cast<int>(owners.size()));

                for (size_t i = 0; i < owners.size(); ++i) {
                    const auto& owner = owners[i];
                    QTableWidgetItem* idItem = new QTableWidgetItem();
                    idItem->setData(Qt::DisplayRole, owner.id);
                    searchResultsTable->setItem(static_cast<int>(i), 0, idItem);
                    searchResultsTable->setItem(static_cast<int>(i), 1,
                                                new QTableWidgetItem(QString:: fromStdString(owner.firstName)));
                    searchResultsTable->setItem(static_cast<int>(i), 2,
                                                new QTableWidgetItem(QString::fromStdString(owner. lastName)));
                    searchResultsTable->setItem(static_cast<int>(i), 3,
                                                new QTableWidgetItem(QString::fromStdString(owner.phone)));
                }
                statusBar()->showMessage(QString("Found %1 owners with dogs of breed '%2'")
                                                 . arg(owners.size()).arg(searchParam), 3000);
                break;
            }
        }
        // Проверяем, есть ли результаты
        if (searchResultsTable->rowCount() == 0) {
            QMessageBox:: information(this, "Search Results",
                                      "No results found for your search criteria.");
            return;
        }

        adjustColumnWidths(searchResultsTable);

    } catch (const std::exception& e) {
        handleException(e, "Search Error");
    }
}

void MainWindow::onSearchResultDoubleClicked(int row, int column) {
    Q_UNUSED(column);
    
    // Only handle double-clicks for "Dogs by Owner" search (searchType == 1)
    if (lastSearchType != 1) {
        return;
    }
    
    try {
        // Get the dog ID from the first column
        QTableWidgetItem* idItem = searchResultsTable->item(row, 0);
        if (!idItem) {
            return;
        }
        
        int dogId = idItem->data(Qt::DisplayRole).toInt();
        
        // Fetch the dog details from the database
        Dog dog = database->getDogById(dogId);
        
        // Show the awards dialog
        showDogAwardsDialog(dog);
        
    } catch (const std::exception& e) {
        handleException(e, "Error Viewing Awards");
    }
}

QLineEdit* MainWindow::createLineEditWithCompleter(const QStringList& suggestions,
                                                   const QString& placeholder,
                                                   QWidget* parent) {
    QLineEdit* edit = new QLineEdit(parent);
    edit->setPlaceholderText(placeholder);

    if (!suggestions.isEmpty()) {
        QCompleter* completer = new QCompleter(suggestions, edit);
        completer->setCaseSensitivity(Qt::CaseInsensitive);
        completer->setFilterMode(Qt::MatchContains);
        completer->setCompletionMode(QCompleter::PopupCompletion);
        completer->setMaxVisibleItems(10);

        // НОВАЯ ЕДИНАЯ СТИЛИЗАЦИЯ ДЛЯ ВСЕХ POPUP
        QAbstractItemView* popup = completer->popup();
        QString popupStyle =
                "QListView {"
                "   background-color: #1a1a1a;"
                "   color: #ffffff;"
                "   border: 1px solid #3a3a3a;"
                "   outline: none;"
                "   padding: 0px;"
                "}"
                "QListView::item {"
                "   padding: 4px 8px;"
                "   color: #ffffff;"
                "   min-height: 20px;"
                "}"
                "QListView::item:hover {"
                "   background-color: #2a2a2a;"
                "}"
                "QListView::item:selected {"
                "   background-color: #3a3a3a;"
                "   color: #ffffff;"
                "}"
                "QScrollBar:vertical {"
                "   background-color: #1a1a1a;"
                "   width: 12px;"
                "   border: none;"
                "}"
                "QScrollBar::handle:vertical {"
                "   background-color: #4a4a4a;"
                "   min-height: 20px;"
                "}"
                "QScrollBar::handle:vertical:hover {"
                "   background-color: #5a5a5a;"
                "}";

        popup->setStyleSheet(popupStyle);
        edit->setCompleter(completer);
    }

    return edit;
}

void MainWindow::onOwnerSelectionChanged() {
    bool hasSelection = ownersTable->currentRow() >= 0;
    editOwnerBtn->setEnabled(hasSelection);
    deleteOwnerBtn->setEnabled(hasSelection);
}

void MainWindow::onJudgeSelectionChanged() {
    bool hasSelection = judgesTable->currentRow() >= 0;
    editJudgeBtn->setEnabled(hasSelection);
    deleteJudgeBtn->setEnabled(hasSelection);
}

void MainWindow::onAwardSelectionChanged() {
    bool hasSelection = awardsTable->currentRow() >= 0;
    editAwardBtn->setEnabled(hasSelection);
    deleteAwardBtn->setEnabled(hasSelection);
}

// ==================== XML ====================

void MainWindow::saveToXml() {
    try {
        QString fileName = QFileDialog::getSaveFileName(this,
                                                        "Save as XML", "exhibition_data.xml", "XML files (*.xml)");

        if (fileName.isEmpty()) return;

        LOG_INFO("Exporting data to XML:  {}", fileName.toStdString());

        xmlManager->exportToXml(fileName,
                                originalDogs,
                                originalOwners,
                                originalJudges,
                                originalAwards);

        showSuccess("Export Successful",
                    QString("Data exported successfully!\n\nFile: %1\n\nRecords exported:\n"
                            "• Dogs: %2\n• Owners: %3\n• Judges: %4\n• Awards: %5")
                            .arg(fileName)
                            .arg(originalDogs.size())
                            .arg(originalOwners.size())
                            .arg(originalJudges.size())
                            .arg(originalAwards. size()));

    } catch (const std::exception& e) {
        handleException(e, "Export Error");
    }
}

void MainWindow::loadFromXml() {
    try {
        QString fileName = QFileDialog::getOpenFileName(this,
                                                        "Load from XML", "", "XML files (*.xml)");

        if (fileName.isEmpty()) return;

        LOG_INFO("Loading XML file info: {}", fileName.toStdString());

        // Получаем статистику файла
        XmlData stats = xmlManager->getXmlStats(fileName);

        QString info = QString(
                "XML File Information:\n\n"
                "File: %1\n"
                "Export Date: %2\n\n"
                "Contents:\n"
                "• Dogs: %3\n"
                "• Owners: %4\n"
                "• Judges: %5\n"
                "• Awards: %6\n"
                "• Total:  %7 records\n\n"
                "To import this data into the database, use 'Import from XML' option.")
                .arg(fileName)
                .arg(stats.exportDate. isEmpty() ? "N/A" : stats.exportDate)
                .arg(stats.dogs.size())
                .arg(stats.owners.size())
                .arg(stats.judges.size())
                .arg(stats.awards.size())
                .arg(stats. totalRecords());

        QMessageBox::information(this, "XML File Info", info);

    } catch (const std::exception& e) {
        handleException(e, "Load Error");
    }
}

void MainWindow:: importFromXml() {
    try {
        QString fileName = QFileDialog::getOpenFileName(this,
                                                        "Import from XML", "", "XML files (*.xml)");

        if (fileName.isEmpty()) return;

        // Подтверждение импорта
        QMessageBox::StandardButton reply = QMessageBox::question(this,
                                                                  "Confirm Import",
                                                                  "This will add data from the XML file to the database.\n\n"
                                                                  "Duplicate records may be created if the data already exists.\n\n"
                                                                  "Continue?",
                                                                  QMessageBox:: Yes | QMessageBox::No,
                                                                  QMessageBox::No);

        if (reply != QMessageBox::Yes) return;

        LOG_INFO("Importing XML to database: {}", fileName.toStdString());

        // Показываем прогресс
        QProgressDialog progress("Importing data...", "Cancel", 0, 100, this);
        progress.setWindowModality(Qt::WindowModal);
        progress.show();
        progress.setValue(10);
        QApplication::processEvents();

        int importedCount = xmlManager->importToDatabase(fileName, database, false);

        progress.setValue(100);

        // Обновляем данные
        refreshAllData();

        showSuccess("Import Successful",
                    QString("Successfully imported %1 records from XML file.")
                            .arg(importedCount));

    } catch (const std::exception& e) {
        handleException(e, "Import Error");
    }
}


// ==================== PDF REPORT ====================

void MainWindow::generatePdfReport() {
    try {
        QString fileName = QFileDialog::getSaveFileName(this,
                                                        "Save PDF Report", "dog_exhibition_report. pdf", "PDF files (*.pdf)");

        if (fileName.isEmpty()) return;

        LOG_INFO("Generating PDF report:  {}", fileName.toStdString());
        generatePdfWithPdfWriter(fileName);

        QMessageBox::information(this, "Success",
                                 "PDF report generated successfully!\n\nFile: " + fileName);
        QDesktopServices::openUrl(QUrl:: fromLocalFile(fileName));

        LOG_INFO("PDF report generated successfully: {}", fileName. toStdString());

    } catch (const std::exception& e) {
        LOG_ERROR("Failed to generate PDF report:  {}", e.what());
        QMessageBox::critical(this, "PDF Generation Error",
                              QString("Failed to generate PDF report: %1").arg(e.what()));
    }
}

void MainWindow::generatePdfWithPdfWriter(const QString& fileName) {
    QPdfWriter pdfWriter(fileName);

    pdfWriter.setPageSize(QPageSize(QPageSize::A4));
    pdfWriter.setPageMargins(QMarginsF(15, 15, 15, 15), QPageLayout::Millimeter);
    pdfWriter.setResolution(96);
    pdfWriter.setTitle("dog Exhibition Report");
    pdfWriter.setCreator("dog Exhibition Management System");

    QPainter painter(&pdfWriter);

    if (!painter.isActive()) {
        throw std::runtime_error("Failed to initialize PDF painter");
    }

    int pageWidth = pdfWriter. width();
    int pageHeight = pdfWriter.height();

    int margin = pageWidth / 40;
    int lineHeight = pageHeight / 50;
    int tableRowHeight = pageHeight / 35;
    int sectionGap = pageHeight / 30;

    QFont titleFont("Arial", 18, QFont::Bold);
    QFont headerFont("Arial", 12, QFont:: Bold);
    QFont tableHeaderFont("Arial", 9, QFont::Bold);
    QFont normalFont("Arial", 9);
    QFont smallFont("Arial", 7);

    int yPos = margin;
    int contentWidth = pageWidth - 2 * margin;

    // Title
    painter.setFont(titleFont);
    painter.setPen(QColor(44, 62, 80));
    QRect titleRect(margin, yPos, contentWidth, lineHeight * 2);
    painter.drawText(titleRect, Qt:: AlignCenter, "dog Exhibition Report");
    yPos += lineHeight * 2 + 10;

    // Date
    painter.setFont(smallFont);
    painter.setPen(QColor(127, 140, 141));
    QRect dateRect(margin, yPos, contentWidth, lineHeight);
    painter. drawText(dateRect, Qt::AlignCenter, "Generated:  " + QDateTime::currentDateTime().toString("dd MMMM yyyy, hh:mm: ss"));
    yPos += lineHeight + 10;

    // Line
    painter.setPen(QPen(QColor(52, 152, 219), 2));
    painter.drawLine(margin, yPos, pageWidth - margin, yPos);
    yPos += sectionGap / 2;

    // Statistics
    painter.setFont(headerFont);
    painter.setPen(QColor(44, 62, 80));
    painter.drawText(margin, yPos + lineHeight, "Summary Statistics");
    yPos += lineHeight + 10;

    painter.setFont(normalFont);
    painter.setPen(Qt::black);

    QString statsText = QString("Dogs: %1  |  Owners:  %2  |  Judges: %3  |  Awards:  %4")
            .arg(dogsTable->rowCount())
            .arg(ownersTable->rowCount())
            .arg(judgesTable->rowCount())
            .arg(awardsTable->rowCount());
    painter.drawText(margin, yPos + lineHeight, statsText);
    yPos += sectionGap;

    // Helper lambdas
    auto calcColWidths = [&](const QVector<double>& percentages) -> QVector<int> {
        QVector<int> widths;
        for (double p : percentages) {
            widths. append(static_cast<int>(contentWidth * p));
        }
        return widths;
    };

    auto drawTableHeader = [&](const QStringList& headers, const QVector<int>& colWidths, int startY) -> int {
        painter.setFont(tableHeaderFont);
        int totalWidth = 0;
        for (int w : colWidths) totalWidth += w;
        painter.fillRect(margin, startY, totalWidth, tableRowHeight, QColor(52, 152, 219));
        painter.setPen(Qt::white);
        int xPos = margin;
        for (int i = 0; i < headers.size(); ++i) {
            QRect cellRect(xPos + 5, startY, colWidths[i] - 10, tableRowHeight);
            painter.drawText(cellRect, Qt::AlignVCenter | Qt::AlignLeft, headers[i]);
            xPos += colWidths[i];
        }
        return startY + tableRowHeight;
    };

    auto drawTableRow = [&](const QStringList& cells, const QVector<int>& colWidths, int startY, bool alternate) -> int {
        painter.setFont(normalFont);
        int totalWidth = 0;
        for (int w : colWidths) totalWidth += w;

        if (alternate) {
            painter.fillRect(margin, startY, totalWidth, tableRowHeight, QColor(248, 248, 248));
        } else {
            painter.fillRect(margin, startY, totalWidth, tableRowHeight, Qt::white);
        }

        painter.setPen(QPen(QColor(220, 220, 220), 1));
        painter.drawRect(margin, startY, totalWidth, tableRowHeight);

        painter.setPen(Qt::black);
        int xPos = margin;
        for (int i = 0; i < cells.size() && i < colWidths.size(); ++i) {
            QRect cellRect(xPos + 5, startY, colWidths[i] - 10, tableRowHeight);
            QString text = cells[i];
            QFontMetrics fm(normalFont);
            if (fm.horizontalAdvance(text) > colWidths[i] - 10) {
                text = fm.elidedText(text, Qt:: ElideRight, colWidths[i] - 15);
            }
            painter.drawText(cellRect, Qt::AlignVCenter | Qt::AlignLeft, text);
            xPos += colWidths[i];
        }
        return startY + tableRowHeight;
    };

    auto drawSectionHeader = [&](const QString& title, int startY) -> int {
        painter. setFont(headerFont);
        painter.setPen(QColor(44, 62, 80));
        painter.drawText(margin, startY + lineHeight, title);
        return startY + lineHeight + 10;
    };

    auto checkNewPage = [&](int requiredSpace) {
        if (yPos + requiredSpace > pageHeight - margin * 2) {
            pdfWriter.newPage();
            yPos = margin;
        }
    };

    // Dogs table
    checkNewPage(sectionGap + tableRowHeight * 3);
    yPos = drawSectionHeader("Registered Dogs", yPos);
    QStringList dogsHeaders = {"ID", "Name", "Breed", "owner", "Awards"};
    QVector<int> dogsColWidths = calcColWidths({0.08, 0.22, 0.25, 0.30, 0.15});
    yPos = drawTableHeader(dogsHeaders, dogsColWidths, yPos);

    for (int row = 0; row < dogsTable->rowCount(); ++row) {
        checkNewPage(tableRowHeight);
        QStringList rowData;
        rowData << QString::number(dogsTable->item(row, 0)->data(Qt::DisplayRole).toInt());
        rowData << dogsTable->item(row, 1)->text();
        rowData << dogsTable->item(row, 2)->text();
        rowData << dogsTable->item(row, 3)->text();
        rowData << QString::number(dogsTable->item(row, 4)->data(Qt::DisplayRole).toInt());
        yPos = drawTableRow(rowData, dogsColWidths, yPos, row % 2 == 1);
    }
    yPos += sectionGap;

    // Owners table
    checkNewPage(sectionGap + tableRowHeight * 3);
    yPos = drawSectionHeader("dog Owners", yPos);
    QStringList ownersHeaders = {"ID", "First Name", "Last Name", "Phone", "Address"};
    QVector<int> ownersColWidths = calcColWidths({0.08, 0.18, 0.18, 0.22, 0.34});
    yPos = drawTableHeader(ownersHeaders, ownersColWidths, yPos);

    for (int row = 0; row < ownersTable->rowCount(); ++row) {
        checkNewPage(tableRowHeight);
        QStringList rowData;
        rowData << QString::number(ownersTable->item(row, 0)->data(Qt::DisplayRole).toInt());
        rowData << ownersTable->item(row, 1)->text();
        rowData << ownersTable->item(row, 2)->text();
        rowData << ownersTable->item(row, 3)->text();
        rowData << ownersTable->item(row, 4)->text();
        yPos = drawTableRow(rowData, ownersColWidths, yPos, row % 2 == 1);
    }
    yPos += sectionGap;

    // Judges table
    checkNewPage(sectionGap + tableRowHeight * 3);
    yPos = drawSectionHeader("Judging Panel", yPos);
    QStringList judgesHeaders = {"ID", "First Name", "Last Name", "Phone", "Specializations"};
    QVector<int> judgesColWidths = calcColWidths({0.08, 0.15, 0.15, 0.20, 0.42});
    yPos = drawTableHeader(judgesHeaders, judgesColWidths, yPos);

    for (int row = 0; row < judgesTable->rowCount(); ++row) {
        checkNewPage(tableRowHeight);
        QStringList rowData;
        rowData << QString::number(judgesTable->item(row, 0)->data(Qt::DisplayRole).toInt());
        rowData << judgesTable->item(row, 1)->text();
        rowData << judgesTable->item(row, 2)->text();
        rowData << judgesTable->item(row, 3)->text();
        rowData << judgesTable->item(row, 4)->text();
        yPos = drawTableRow(rowData, judgesColWidths, yPos, row % 2 == 1);
    }
    yPos += sectionGap;

    // Awards table
    checkNewPage(sectionGap + tableRowHeight * 3);
    yPos = drawSectionHeader("Awards", yPos);
    QStringList awardsHeaders = {"ID", "award", "Date", "dog", "judge"};
    QVector<int> awardsColWidths = calcColWidths({0.08, 0.27, 0.15, 0.25, 0.25});
    yPos = drawTableHeader(awardsHeaders, awardsColWidths, yPos);

    for (int row = 0; row < awardsTable->rowCount(); ++row) {
        checkNewPage(tableRowHeight);
        QStringList rowData;
        rowData << QString::number(awardsTable->item(row, 0)->data(Qt::DisplayRole).toInt());
        rowData << awardsTable->item(row, 1)->text();
        rowData << awardsTable->item(row, 2)->text();
        rowData << awardsTable->item(row, 3)->text();
        rowData << awardsTable->item(row, 5)->text();
        yPos = drawTableRow(rowData, awardsColWidths, yPos, row % 2 == 1);
    }

    // Footer
    painter.setFont(smallFont);
    painter.setPen(QColor(127, 140, 141));
    QString footer = QString("dog Exhibition Management System | Total records: %1")
            .arg(dogsTable->rowCount() + ownersTable->rowCount() + judgesTable->rowCount() + awardsTable->rowCount());
    QRect footerRect(margin, pageHeight - margin, contentWidth, lineHeight);
    painter.drawText(footerRect, Qt::AlignCenter, footer);

    painter.end();
    LOG_DEBUG("PDF generation completed");
}

// ==================== HTML REPORT ====================

void MainWindow::generateHtmlReport() {
    try {
        QString fileName = QFileDialog::getSaveFileName(this,
                                                        "Save HTML Report", "dog_exhibition_report.html", "HTML files (*.html)");

        if (fileName. isEmpty()) return;

        LOG_INFO("Generating HTML report:  {}", fileName.toStdString());

        QFile file(fileName);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            throw std::runtime_error("Failed to open file for writing");
        }

        QTextStream stream(&file);
        stream. setEncoding(QStringConverter:: Utf8);
        stream << generateHtmlContent();
        file.close();

        QMessageBox::information(this, "Success",
                                 "HTML report generated successfully!\n\nFile: " + fileName);
        QDesktopServices:: openUrl(QUrl::fromLocalFile(fileName));

        LOG_INFO("HTML report generated successfully: {}", fileName.toStdString());

    } catch (const std:: exception& e) {
        LOG_ERROR("Failed to generate HTML report: {}", e.what());
        QMessageBox::critical(this, "HTML Generation Error",
                              QString("Failed to generate HTML report: %1").arg(e.what()));
    }
}

QString MainWindow::generateHtmlContent() {
    QString html;
    QTextStream stream(&html);

    stream << R"(<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>dog Exhibition Report</title>
    <style>
        * { margin: 0; padding: 0; box-sizing: border-box; }
        body { font-family: 'Segoe UI', Arial, sans-serif; font-size: 14px; line-height: 1.5; color: #1a1a2e; background-color: #f8f9fa; padding: 24px; }
        .container { max-width: 1100px; margin: 0 auto; background:  white; box-shadow: 0 4px 20px rgba(0,0,0,0.08); border-radius: 12px; overflow: hidden; }
        . header { background: linear-gradient(135deg, #1a1a2e 0%, #2d3748 100%); color: white; padding: 40px; text-align: center; }
        .header h1 { font-size: 32px; font-weight: 600; margin-bottom: 8px; }
        . header . date { font-size:  14px; color: #a0aec0; }
        .content { padding: 32px; }
        .statistics { display: flex; justify-content:  space-around; flex-wrap: wrap; margin-bottom: 40px; padding: 24px; background: #f8f9fa; border-radius:  12px; }
        .stat-item { text-align: center; padding: 16px 24px; }
        .stat-number { font-size:  36px; font-weight: bold; color:  #60a5fa; }
        .stat-label { font-size: 12px; color: #6b7280; text-transform: uppercase; letter-spacing: 1px; margin-top: 4px; }
        .section { margin-bottom:  40px; }
        .section-header { font-size: 18px; font-weight: 600; color: #1a1a2e; padding-bottom: 12px; margin-bottom: 16px; border-bottom: 2px solid #60a5fa; }
        table { width: 100%; border-collapse:  collapse; font-size: 14px; }
        th { background:  #f3f4f6; color: #6b7280; padding: 14px 12px; text-align: left; font-weight: 600; font-size: 11px; text-transform: uppercase; letter-spacing: 0.5px; }
        td { padding: 14px 12px; border-bottom: 1px solid #e5e7eb; }
        tr: hover { background-color: #f9fafb; }
        .footer { text-align: center; padding: 24px; background: #f8f9fa; color: #6b7280; font-size: 13px; border-top: 1px solid #e5e7eb; }
        @media print { body { background: white; padding: 0; } . container { box-shadow: none; } }
    </style>
</head>
<body>
    <div class="container">
        <div class="header">
            <h1>dog Exhibition Report</h1>
            <div class="date">Generated: )" << QDateTime::currentDateTime().toString("dd MMMM yyyy, hh: mm:ss") << R"(</div>
        </div>
        <div class="content">
            <div class="statistics">
                <div class="stat-item"><div class="stat-number">)" << dogsTable->rowCount() << R"(</div><div class="stat-label">Dogs</div></div>
                <div class="stat-item"><div class="stat-number">)" << ownersTable->rowCount() << R"(</div><div class="stat-label">Owners</div></div>
                <div class="stat-item"><div class="stat-number">)" << judgesTable->rowCount() << R"(</div><div class="stat-label">Judges</div></div>
                <div class="stat-item"><div class="stat-number">)" << awardsTable->rowCount() << R"(</div><div class="stat-label">Awards</div></div>
            </div>

            <div class="section">
                <h2 class="section-header">Registered Dogs</h2>
                <table><thead><tr><th>ID</th><th>Name</th><th>Breed</th><th>owner</th><th>Awards</th></tr></thead><tbody>
)";

    for (int i = 0; i < dogsTable->rowCount(); ++i) {
        stream << "<tr>";
        stream << "<td>" << dogsTable->item(i, 0)->data(Qt::DisplayRole).toInt() << "</td>";
        stream << "<td>" << dogsTable->item(i, 1)->text().toHtmlEscaped() << "</td>";
        stream << "<td>" << dogsTable->item(i, 2)->text().toHtmlEscaped() << "</td>";
        stream << "<td>" << dogsTable->item(i, 3)->text().toHtmlEscaped() << "</td>";
        stream << "<td>" << dogsTable->item(i, 4)->data(Qt::DisplayRole).toInt() << "</td>";
        stream << "</tr>\n";
    }

    stream << R"(</tbody></table></div>
            <div class="section">
                <h2 class="section-header">dog Owners</h2>
                <table><thead><tr><th>ID</th><th>First Name</th><th>Last Name</th><th>Phone</th><th>Address</th></tr></thead><tbody>
)";

    for (int i = 0; i < ownersTable->rowCount(); ++i) {
        stream << "<tr>";
        stream << "<td>" << ownersTable->item(i, 0)->data(Qt::DisplayRole).toInt() << "</td>";
        stream << "<td>" << ownersTable->item(i, 1)->text().toHtmlEscaped() << "</td>";
        stream << "<td>" << ownersTable->item(i, 2)->text().toHtmlEscaped() << "</td>";
        stream << "<td>" << ownersTable->item(i, 3)->text().toHtmlEscaped() << "</td>";
        stream << "<td>" << ownersTable->item(i, 4)->text().toHtmlEscaped() << "</td>";
        stream << "</tr>\n";
    }

    stream << R"(</tbody></table></div>
            <div class="section">
                <h2 class="section-header">Judging Panel</h2>
                <table><thead><tr><th>ID</th><th>First Name</th><th>Last Name</th><th>Phone</th><th>Specializations</th></tr></thead><tbody>
)";

    for (int i = 0; i < judgesTable->rowCount(); ++i) {
        stream << "<tr>";
        stream << "<td>" << judgesTable->item(i, 0)->data(Qt::DisplayRole).toInt() << "</td>";
        stream << "<td>" << judgesTable->item(i, 1)->text().toHtmlEscaped() << "</td>";
        stream << "<td>" << judgesTable->item(i, 2)->text().toHtmlEscaped() << "</td>";
        stream << "<td>" << judgesTable->item(i, 3)->text().toHtmlEscaped() << "</td>";
        stream << "<td>" << judgesTable->item(i, 4)->text().toHtmlEscaped() << "</td>";
        stream << "</tr>\n";
    }

    stream << R"(</tbody></table></div>
            <div class="section">
                <h2 class="section-header">Awards</h2>
                <table><thead><tr><th>ID</th><th>award</th><th>Date</th><th>dog</th><th>Breed</th><th>judge</th></tr></thead><tbody>
)";

    for (int i = 0; i < awardsTable->rowCount(); ++i) {
        stream << "<tr>";
        stream << "<td>" << awardsTable->item(i, 0)->data(Qt::DisplayRole).toInt() << "</td>";
        stream << "<td>" << awardsTable->item(i, 1)->text().toHtmlEscaped() << "</td>";
        stream << "<td>" << awardsTable->item(i, 2)->text().toHtmlEscaped() << "</td>";
        stream << "<td>" << awardsTable->item(i, 3)->text().toHtmlEscaped() << "</td>";
        stream << "<td>" << awardsTable->item(i, 4)->text().toHtmlEscaped() << "</td>";
        stream << "<td>" << awardsTable->item(i, 5)->text().toHtmlEscaped() << "</td>";
        stream << "</tr>\n";
    }

    stream << R"(</tbody></table></div>
        </div>
        <div class="footer">dog Exhibition Management System | Total records: )"
           << (dogsTable->rowCount() + ownersTable->rowCount() + judgesTable->rowCount() + awardsTable->rowCount())
           << R"(</div>
    </div>
</body>
</html>
)";

    return html;
}

// ==================== LOGS ====================

void MainWindow::openLogsFolder() {
    std::filesystem::path logsPath = std::filesystem::absolute("logs");

    if (!std:: filesystem::exists(logsPath)) {
        std::filesystem::create_directories(logsPath);
    }

    QString absolutePath = QString::fromStdString(logsPath. string());
    QDesktopServices::openUrl(QUrl:: fromLocalFile(absolutePath));
    LOG_INFO("Opened logs folder: {}", logsPath.string());
}

// ==================== ERROR HANDLING ====================

void MainWindow::showValidationError(const QString& message) {
    QMessageBox::warning(this, "Validation Error", message);
    LOG_WARN("Validation error: {}", message. toStdString());
}

//void MainWindow::showValidationError(const QString& title, const QString& message) {
//    QMessageBox::warning(this, title, message);
//    LOG_WARN("{}:  {}", title.toStdString(), message.toStdString());
//}

void MainWindow::showSuccess(const QString& title, const QString& message) {
    LOG_INFO("{}: {}", title.toStdString(), message.toStdString());
    QMessageBox::information(this, title, message);
}

void MainWindow::handleException(const std::exception& e, const QString& context) {
    Q_UNUSED(context);
    QString errorMsg;

    // Определяем тип исключения для более информативного сообщения
    if (dynamic_cast<const DatabaseConnectionException*>(&e)) {
        errorMsg = "Database is not connected.  Please check your connection. ";
    } else if (auto* rnf = dynamic_cast<const RecordNotFoundException*>(&e)) {
        errorMsg = QString("Record not found: %1").arg(e.what());
    } else if (auto* ve = dynamic_cast<const ValidationException*>(&e)) {
        errorMsg = QString("Validation error: %1").arg(e.what());
    } else if (auto* de = dynamic_cast<const DependencyException*>(&e)) {
        errorMsg = QString("Cannot complete operation:  %1").arg(e.what());
    } else if (auto* je = dynamic_cast<const JudgeSpecializationException*>(&e)) {
        errorMsg = QString("Specialization error: %1").arg(e.what());
    } else if (dynamic_cast<const XmlException*>(&e)) {
        errorMsg = QString("XML error:  %1").arg(e.what());
    } else if (dynamic_cast<const FileException*>(&e)) {
        errorMsg = QString("File error: %1").arg(e.what());
    } else {
        errorMsg = QString:: fromStdString(e.what());
    }

    showValidationError(errorMsg);
}

// ==================== MULTITHREADED REPORT ====================

void MainWindow::generateMultithreadedReport() {
    try {
        // Сначала экспортируем текущие данные во временный XML
        QString inputXml = QFileDialog::getSaveFileName(this,
                                                        "Save Input XML (Step 1)", "input_data.xml", "XML files (*.xml)");

        if (inputXml.isEmpty()) return;

        QString outputXml = QFileDialog::getSaveFileName(this,
                                                         "Save Processed XML (Step 2)", "processed_data.xml", "XML files (*. xml)");

        if (outputXml.isEmpty()) return;

        QString outputHtml = QFileDialog::getSaveFileName(this,
                                                          "Save HTML Report (Step 3)", "threaded_report.html", "HTML files (*.html)");

        if (outputHtml.isEmpty()) return;

        // Сохраняем путь к HTML для последующего открытия
        lastGeneratedHtmlPath = outputHtml;

        LOG_INFO("Starting multithreaded report generation");
        LOG_DEBUG("  Input XML: {}", inputXml. toStdString());
        LOG_DEBUG("  Output XML: {}", outputXml.toStdString());
        LOG_DEBUG("  Output HTML: {}", outputHtml.toStdString());

        // Сначала экспортируем текущие данные
        xmlManager->exportToXml(inputXml,
                                originalDogs,
                                originalOwners,
                                originalJudges,
                                originalAwards);

        // Создаём диалог прогресса
        progressDialog = new QProgressDialog("Generating multithreaded report.. .", "Cancel", 0, 100, this);
        progressDialog->setWindowModality(Qt::WindowModal);
        progressDialog->setAutoClose(false);
        progressDialog->setAutoReset(false);
        progressDialog->show();

        connect(progressDialog, &QProgressDialog::canceled, [this]() {
            threadsManager->cancel();
            progressDialog->close();
        });

        // Запускаем многопоточную обработку
        threadsManager->startThreadedOperation(inputXml, outputXml, outputHtml);

    } catch (const std::exception& e) {
        handleException(e, "Multithreaded Report Error");
    }
}

void MainWindow:: onThreadsCompleted() {
    LOG_INFO("Multithreaded report generation completed");

    if (progressDialog) {
        progressDialog->setValue(100);
        progressDialog->setLabelText("Report generation completed!");

        QTimer::singleShot(500, [this]() {
            if (progressDialog) {
                progressDialog->close();
                delete progressDialog;
                progressDialog = nullptr;
            }

            QMessageBox::StandardButton reply = QMessageBox:: question(this,
                                                                       "Report Generated",
                                                                       "Multithreaded HTML report has been generated successfully!\n\n"
                                                                       "Would you like to open it in your browser?",
                                                                       QMessageBox::Yes | QMessageBox::No,
                                                                       QMessageBox:: Yes);

            if (reply == QMessageBox::Yes && ! lastGeneratedHtmlPath.isEmpty()) {
                QDesktopServices::openUrl(QUrl:: fromLocalFile(lastGeneratedHtmlPath));
                LOG_INFO("Opened generated HTML report:  {}", lastGeneratedHtmlPath. toStdString());
            }
        });
    }
}

void MainWindow::onThreadsFailed(const QString& error) {
    LOG_ERROR("Multithreaded report failed: {}", error.toStdString());

    if (progressDialog) {
        progressDialog->close();
        delete progressDialog;
        progressDialog = nullptr;
    }

    showValidationError("Report Generation Failed");
}

void MainWindow::onThreadsProgress(int percent, const QString& stage) {
    if (progressDialog) {
        progressDialog->setValue(percent);
        progressDialog->setLabelText(stage);
    }
}



// ==================== CLOSE EVENT ====================

void MainWindow::closeEvent(QCloseEvent *event) {
    // Проверяем, есть ли активные потоки
    if (threadsManager && threadsManager->isRunning()) {
        QMessageBox::StandardButton reply = QMessageBox::question(this,
                                                                  "Confirm Exit",
                                                                  "A multithreaded operation is in progress.\n\n"
                                                                  "Do you want to cancel it and exit?",
                                                                  QMessageBox::Yes | QMessageBox::No,
                                                                  QMessageBox::No);

        if (reply == QMessageBox::Yes) {
            threadsManager->cancel();
            event->accept();
        } else {
            event->ignore();
        }
    } else {
        event->accept();
    }
}

void MainWindow::updateButtonStyles() {
    bool isDark = (currentTheme.type == ThemeType::Dark);

    QList<QPushButton*> buttons = findChildren<QPushButton*>();
    for (QPushButton* btn : buttons) {
//        if (btn->parent() != this && btn->parent() != centralWidget()) {
//            continue;
//        }

        QString buttonStyle;
        QString text = btn->text().toLower();

        if (text.contains("add")) {
            // Success style - ЗЕЛЕНАЯ
            buttonStyle = QString(
                    "QPushButton {"
                    "   background-color: #22c55e;"
                    "   color: #ffffff;"
                    "   border: 1px solid #22c55e;"
                    "   border-radius: 4px;"
                    "   padding: 6px 12px;"
                    "   font-weight: 500;"
                    "}"
                    "QPushButton:hover { background-color: #16a34a; }"
                    "QPushButton:pressed { background-color: #15803d; }"
                    "QPushButton:disabled {"
                    "   background-color: %1;"
                    "   color: %2;"
                    "}"
            ).arg(
                    isDark ? "#2a2a2a" : "#e8e8e8",
                    isDark ? "#666666" : "#999999"
            );
        } else if (text.contains("edit")) {
            // Primary style - ФИОЛЕТОВАЯ
            buttonStyle = QString(
                    "QPushButton {"
                    "   background-color: #8b5cf6;"
                    "   color: #ffffff;"
                    "   border: 1px solid #8b5cf6;"
                    "   border-radius: 4px;"
                    "   padding: 6px 12px;"
                    "   font-weight: 500;"
                    "}"
                    "QPushButton:hover { background-color: #7c3aed; }"
                    "QPushButton:pressed { background-color: #6d28d9; }"
                    "QPushButton:disabled {"
                    "   background-color: #4c1d95;"
                    "   color: #a78bfa;"
                    "}"
            );
        } else if (text.contains("delete")) {
            // Danger style - КРАСНАЯ
            buttonStyle = QString(
                    "QPushButton {"
                    "   background-color: #ef4444;"
                    "   color: #ffffff;"
                    "   border: 1px solid #ef4444;"
                    "   border-radius: 4px;"
                    "   padding: 6px 12px;"
                    "   font-weight: 500;"
                    "}"
                    "QPushButton:hover { background-color: #dc2626; }"
                    "QPushButton:pressed { background-color: #b91c1c; }"
                    "QPushButton:disabled {"
                    "   background-color: #7f1d1d;"
                    "   color: #fca5a5;"
                    "}"
            );
        } else {
            // Default style для refresh, view, align
            buttonStyle = QString(
                    "QPushButton {"
                    "   background-color: %1;"
                    "   color: %2;"
                    "   border: 1px solid %3;"
                    "   border-radius: 4px;"
                    "   padding: 6px 12px;"
                    "   font-weight: 500;"
                    "}"
                    "QPushButton:hover { background-color: %4; }"
                    "QPushButton:pressed { background-color: %5; }"
                    "QPushButton:disabled {"
                    "   background-color: %6;"
                    "   color: %7;"
                    "}"
            ).arg(
                    isDark ? "#3d3d3d" : "#f0f0f0",
                    isDark ? "#ffffff" : "#333333",
                    isDark ? "#555555" : "#c0c0c0",
                    isDark ? "#4d4d4d" : "#e0e0e0",
                    isDark ? "#2d2d2d" : "#d0d0d0",
                    isDark ? "#2a2a2a" : "#e8e8e8",
                    isDark ? "#666666" : "#999999"
            );
        }

        btn->setStyleSheet(buttonStyle);
        btn->setCursor(Qt::PointingHandCursor);
    }
}

void MainWindow::saveTableState(QTableWidget* table, int& scrollPos, int& selectedRow) {
    scrollPos = table->verticalScrollBar()->value();
    selectedRow = table->currentRow();
}

void MainWindow::restoreTableState(QTableWidget* table, int scrollPos, int selectedRow) {
    if (selectedRow >= 0 && selectedRow < table->rowCount()) {
        table->selectRow(selectedRow);
    }
    table->verticalScrollBar()->setValue(scrollPos);
}

// ==================== PrioritizedCompleter ====================

PrioritizedCompleter:: PrioritizedCompleter(const QStringList& items, QObject* parent)
        : QCompleter(parent), allItems(items) {

    model = new QStringListModel(this);
    setModel(model);
    setCaseSensitivity(Qt::CaseInsensitive);
    setCompletionMode(QCompleter::PopupCompletion);
    setMaxVisibleItems(10);
}

void PrioritizedCompleter::updateCompletions(const QString& prefix) {
    // Если префикс пустой, показываем все элементы
    if (prefix.isEmpty()) {
        model->setStringList(allItems);
        return;
    }

    QStringList startsWithList;
    QStringList containsList;
    QString lowerPrefix = prefix.toLower();

    for (const QString& item : allItems) {
        QString lowerItem = item.toLower();
        if (lowerItem.startsWith(lowerPrefix)) {
            startsWithList.append(item);
        } else if (lowerItem.contains(lowerPrefix)) {
            containsList.append(item);
        }
    }

    // Объединяем списки (сначала те, что начинаются на префикс)
    QStringList finalItems = startsWithList + containsList;
    model->setStringList(finalItems);
}