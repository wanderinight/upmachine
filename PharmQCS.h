#pragma once

#include <QtWidgets/QMainWindow>
#include <QTimer>
#include <QLabel>
#include <QPushButton>
#include <QToolButton>
#include <QStackedWidget>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QMap>
#include <QCloseEvent>
#include "DatabaseManager.h" // For UserInfo

// Forward declarations
class RecipePage;
class MainPage;
class UserPage;
class PrintPage;
class ReportPage;
class SettingsPage;
class RecipeListPage;

// Define module data structure
struct ModuleData {
    QString name;
    QString icon;
    QString color;
};

class PharmQCS : public QMainWindow
{
    Q_OBJECT

public:
    PharmQCS(QWidget* parent = nullptr);
    ~PharmQCS();

    void setUserInfo(const UserInfo& info);
    void setOperationMode(bool manualMode);
    
    // 通知配方页面加载配方（从主页面调用）
    void loadRecipeInRecipePage(const QString& filePath);

protected:
    // Core function: Intercept close event to prevent exit
    void closeEvent(QCloseEvent* event) override;

private slots:
    void updateDateTime();

    // Slot: Main menu item selected
    void onMainMenuSelected(int index);

    // Slot: Back button clicked
    void onBackToHome();
    void onRestoreCurrentRecipe();

    void onRecipeListEditRequested(const QString& filePath);

private:
    // UI Components
    QWidget* m_topContainer;    // Top black area
    QHBoxLayout* m_topLayout;   // Top layout (dynamic)

    QWidget* m_statusBar;       // Middle gray status bar
    QStackedWidget* m_stackedWidget; // White content area

    QLabel* m_breadCrumb;    // Breadcrumb navigation
    
    // Status bar labels
    QLabel* m_userNameLabel;      // 登录者名称
    QLabel* m_permissionLabel;    // 权限等级
    QLabel* m_versionLabel;       // 软件版本号
    QLabel* m_modeLabel;          // 当前模式
    QLabel* m_dateTimeLabel;      // 时间
    QLabel* m_logoLabel;          // 企业LOGO

    QLabel* m_networkStatusLabel; // 局域网状态
    QLabel* m_starDStatusLabel;   // StarD状态
    QLabel* m_masStatusLabel;     // MAS状态
    QLabel* m_pressStatusLabel;   // 压片机状态
    QLabel* m_printerStatusLabel; // 打印机状态

    QTimer* m_timer;
    
    RecipePage* m_recipePage; // Recipe page pointer
    RecipeListPage* m_recipeListPage; // Recipe list pointer
    MainPage* m_mainPage;     // Main page pointer
    UserPage* m_userPage;      // User page pointer
    PrintPage* m_printPage;   // Print page pointer
    ReportPage* m_reportPage; // Report page pointer
    SettingsPage* m_settingsPage; // Settings page pointer
    bool m_isManualMode;      // 当前模式(true=手动, false=自动)
    UserInfo m_userInfo;      // Current logged-in user
    int m_recipeListStackIndex = -1;

    // Data config: Store info for each module (Key: Index)
    QMap<int, ModuleData> m_modules;

    // Initialization functions
    void initData();     // Initialize menu data
    void setupUI();
    void initTopHeader();
    void initStatusBar();
    void initContentPages();
    void initStyle();

    // Core logic: Refresh top navigation bar based on state
    // isSubPage: true=Show subpage mode (Back + Current), false=Show main menu mode (All)
    // currentIndex: Currently selected page index
    void updateTopHeader(bool isSubPage, int currentIndex = -1);

    // Helper: Update button selection state (highlight selected button)
    void updateButtonSelection(int selectedIndex);

    // Helper: Create nav item Widget
    // isBackBtn: Whether it's a back button (special style)
    QWidget* createNavItem(const QString& labelText, const QString& iconText, int pageIndex, const QString& colorBar, bool isBackBtn = false);

    // Helper: Clear all widgets in layout
    void clearLayout(QLayout* layout);
    
    // Helper: Update status bar information
    void updateStatusBar();
    
    // Helper: Get software version
    QString getSoftwareVersion() const;
    
    // Helper: Get current mode
    QString getCurrentMode() const;
    
    // Helper: Get online status
    bool getNetworkStatus() const;
    bool getStarDStatus() const;
    bool getMasStatus() const;
    bool getPressStatus() const;
    bool getPrinterStatus() const;

    // Helper: Update single status label
    void updateStatusLabel(QLabel* label, bool connected);

    // Recipe list helpers
    void showRecipeListPage();
};