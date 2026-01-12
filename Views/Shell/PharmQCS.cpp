#include "PharmQCS.h"
#include "Views/Recipes/RecipePage.h"
#include "Views/Recipes/RecipeListPage.h"
#include "Views/Main/MainPage.h"
#include "Views/Users/UserPage.h"
#include "Views/Printing/PrintPage.h"
#include "Views/Printing/ReportPage.h"
#include "Views/Settings/SettingsPage.h"
#include <QDateTime>
#include <QDebug>
#include <QPixmap>
#include <QMessageBox>

PharmQCS::PharmQCS(QWidget* parent)
    : QMainWindow(parent)
    , m_recipePage(nullptr)
    , m_recipeListPage(nullptr)
    , m_mainPage(nullptr)
    , m_userPage(nullptr)
    , m_printPage(nullptr)
    , m_reportPage(nullptr)
    , m_settingsPage(nullptr)
    , m_currentMode("自动")  // 默认自动模式
    , m_recipeListStackIndex(-1)
{
    // 1. Set window flags
    this->setWindowFlags(Qt::FramelessWindowHint | Qt::Window);

    // 2. Initialize
    initData();
    setupUI();
    initStyle();

    m_timer = new QTimer(this);
    connect(m_timer, &QTimer::timeout, this, &PharmQCS::updateDateTime);
    m_timer->start(1000);
    updateDateTime();

    // 3. Default to Main Page (主界面)
    m_stackedWidget->setCurrentIndex(1);  // MainPage is at index 1
    updateTopHeader(false);  // 显示所有导航按钮，不显示返回按钮（主页面按钮会自动高亮）
    updateButtonSelection(-1);

    // 4. Show full screen
    this->showFullScreen();
}

PharmQCS::~PharmQCS()
{
}

void PharmQCS::setUserInfo(const UserInfo& info)
{
    m_userInfo = info;
    
    if (m_mainPage) {
        m_mainPage->setUserInfo(info);
        
        // 登录后自动连接PLC
        QTimer::singleShot(1000, this, [this]() {
            m_mainPage->connectToPlc("192.168.1.88", 502, 1);
        });
    }
    
    updateStatusBar();
}

void PharmQCS::setOperationMode(const QString& mode)
{
    // 检查模式是否发生变化
    if (m_currentMode == mode) {
        return;
    }

    // 验证模式值
    if (mode != "手动模式" && mode != "自动模式" && mode != "调试模式") {
        qWarning() << "无效的运行模式:" << mode;
        return;
    }

    // 更新当前模式（去掉"模式"后缀）
    if (mode == "手动模式") {
        m_currentMode = "手动";
    } else if (mode == "自动模式") {
        m_currentMode = "自动";
    } else if (mode == "调试模式") {
        m_currentMode = "调试";
    }

    // 更新状态栏
    updateStatusBar();
}

void PharmQCS::setDatabaseManager(DatabaseManager* dbManager)
{
    if (m_reportPage) {
        m_reportPage->setDatabaseManager(dbManager);
        qDebug() << "DatabaseManager set to ReportPage";
    }
}

void PharmQCS::loadRecipeInRecipePage(const QString& filePath)
{
    if (m_recipePage && !filePath.isEmpty()) {
        m_recipePage->loadRecipeFromFilePath(filePath);
        qDebug() << "已通知配方页面加载配方:" << filePath;
    }
}

// --- Core: Prevent Exit ---
void PharmQCS::closeEvent(QCloseEvent* event)
{
    event->ignore();
}

void PharmQCS::initData()
{
    // Configure all menu items
    // Use -1 for Main Page to place it first (or handle logic to show it first)
    m_modules[-1] = { "主页", ":/image/Vector.png", "" }; // Main Page (Icon only) - Already set
    m_modules[0] = { "配方", ":/image/peifang 1.png", "" }; // Recipe
    m_modules[1] = { "打印", ":/image/tianchongxing- 1.png", "" }; // Print
    m_modules[2] = { "设置", ":/image/shezhi 1.png", "" }; // Settings
    m_modules[3] = { "服务", ":/image/gongju-fill 1.png", "" }; // Service
    m_modules[4] = { "用户", ":/image/yonghu 1.png", "" }; // User
    m_modules[5] = { "报告", ":/image/baogao 1.png", "" }; // Report
}

void PharmQCS::setupUI()
{
    QWidget* centralWidget = new QWidget(this);
    this->setCentralWidget(centralWidget);

    QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // 1. Top Header
    initTopHeader();
    mainLayout->addWidget(m_topContainer);

    // 2. Status Bar
    initStatusBar();
    mainLayout->addWidget(m_statusBar);

    // 3. Content Area
    m_stackedWidget = new QStackedWidget(this);
    initContentPages();
    mainLayout->addWidget(m_stackedWidget);
}

void PharmQCS::initTopHeader()
{
    m_topContainer = new QWidget(this);
    m_topContainer->setFixedHeight(120);
    m_topContainer->setObjectName("TopHeader");

    m_topLayout = new QHBoxLayout(m_topContainer);
    m_topLayout->setContentsMargins(20, 10, 20, 10);
    m_topLayout->setSpacing(15);

    // 创建退出登录按钮容器（将在 updateTopHeader 中添加到布局）
    m_logoutContainer = new QWidget(m_topContainer);
    QVBoxLayout* logoutLayout = new QVBoxLayout(m_logoutContainer);
    logoutLayout->setContentsMargins(0, 0, 0, 0);
    logoutLayout->setSpacing(5);
    logoutLayout->setAlignment(Qt::AlignBottom | Qt::AlignHCenter);

    // 标签
    QLabel* logoutLabel = new QLabel("退出登录", m_logoutContainer);
    logoutLabel->setAlignment(Qt::AlignCenter);
    logoutLabel->setStyleSheet("color: #FFFFFF; font-size: 14px; font-family: Arial; font-weight: bold;");
    logoutLayout->addWidget(logoutLabel);

    // 按钮
    m_logoutBtn = new QToolButton(m_logoutContainer);
    // m_logoutBtn->setText("🚪"); // Removed emoji
    QPixmap logoutPix(":/image/tuichu 1.png"); // Revert to 1x
    if (!logoutPix.isNull()) {
        m_logoutBtn->setIcon(QIcon(logoutPix));
        m_logoutBtn->setIconSize(QSize(40, 40));
    }
    m_logoutBtn->setToolTip("退出登录");
    m_logoutBtn->setFixedSize(90, 80);
    m_logoutBtn->setCursor(Qt::PointingHandCursor);
    m_logoutBtn->setObjectName("LogoutButton");
    m_logoutBtn->setStyleSheet(R"(
        QToolButton#LogoutButton { 
            background-color: rgba(255, 255, 255, 0.08);
            border: 1px solid rgba(255, 255, 255, 0.25);
            border-radius: 10px;
            padding: 5px;
        }
        QToolButton#LogoutButton:hover { 
            background-color: rgba(255, 255, 255, 0.12);
            border: 1px solid rgba(255, 255, 255, 0.4);
        }
        QToolButton#LogoutButton:pressed {
            background-color: rgba(255, 255, 255, 0.15);
            border: 1px solid rgba(255, 255, 255, 0.6);
        }
    )");
    connect(m_logoutBtn, &QToolButton::clicked, this, &PharmQCS::onLogoutClicked);
    logoutLayout->addWidget(m_logoutBtn);
}

// --- Core Logic: Dynamic Header ---
void PharmQCS::updateTopHeader(bool isSubPage, int currentIndex)
{
    // 1. Clear current layout
    clearLayout(m_topLayout);

    if (!isSubPage) {
        // === Mode A: Main Menu ===
        if (m_breadCrumb) {
            m_breadCrumb->clear();
        }

        // Add all modules
        for (auto it = m_modules.begin(); it != m_modules.end(); ++it) {
            int idx = it.key();
            ModuleData data = it.value();

            QWidget* item = createNavItem(data.name, data.icon, idx, data.color, false);
            m_topLayout->addWidget(item);
            
            // 如果是主页面按钮（index=-1），设置为选中状态
            if (idx == -1) {
                QToolButton* btn = item->findChild<QToolButton*>();
                if (btn) {
                    btn->setChecked(true);
                }
            }
        }

        m_topLayout->addStretch();
        
        // 添加退出登录按钮到最右边
        m_topLayout->addWidget(m_logoutContainer);
    }
    else {
        // === Mode B: Sub Page ===
        if (m_modules.contains(currentIndex)) {
            ModuleData currentData = m_modules[currentIndex];
            if (m_breadCrumb) {
                m_breadCrumb->setText(currentData.name);
            }

            // 1. Back Button
            QWidget* backItem = createNavItem("回退", ":/image/Frame 1.png", -99, "#FFFFFF", true); // Revert to 1x
            m_topLayout->addWidget(backItem);

            QWidget* recipeListItem = nullptr;
            QWidget* currentRecipeShortcut = nullptr;
            QWidget* currentItem = nullptr;

            // 2. 特殊处理：配方页面（index=0）添加自定义按钮
            if (currentIndex == 0) {
                currentRecipeShortcut = createNavItem("当前配方", ":/image/peifang 1.png", -96, "#FFD700", false);
                m_topLayout->addWidget(currentRecipeShortcut);

                QWidget* newRecipeItem = createNavItem("新建配方", ":/image/Group 37.png", -98, "#52C41A", false);
                m_topLayout->addWidget(newRecipeItem);

                // 添加打印配方按钮
                QWidget* printRecipeItem = createNavItem("打印配方", ":/image/tianchongxing- 1.png", -95, "#1890FF", false);
                m_topLayout->addWidget(printRecipeItem);

                recipeListItem = createNavItem("配方列表", ":/image/Subtract.png", -97, "#FFD700", false);
            }

            // 3. Current Page Button（除配方页面外）
            if (currentIndex != 0) {
                currentItem = createNavItem(currentData.name, currentData.icon, currentIndex, currentData.color, false);

                // Force checked state
                QToolButton* btn = currentItem->findChild<QToolButton*>();
                if (btn) {
                    btn->setChecked(true);
                }

                m_topLayout->addWidget(currentItem);
            }

            if (recipeListItem) {
                m_topLayout->addWidget(recipeListItem);
            }

            // 4. Stretch
            m_topLayout->addStretch();
            
            // 添加退出登录按钮到最右边
            m_topLayout->addWidget(m_logoutContainer);
        }
    }
}

QWidget* PharmQCS::createNavItem(const QString& labelText, const QString& iconText, int pageIndex, const QString& colorBar, bool isBackBtn)
{
    QWidget* container = new QWidget(this);
    QVBoxLayout* layout = new QVBoxLayout(container);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(5);
    layout->setAlignment(Qt::AlignBottom | Qt::AlignHCenter);

    // Label
    QLabel* label = new QLabel(labelText, container);
    label->setAlignment(Qt::AlignCenter);
    label->setStyleSheet("color: #FFFFFF; font-size: 14px; font-family: Arial; font-weight: bold;");
    layout->addWidget(label);

    // Button
    QToolButton* btn = new QToolButton(container);
    // Use path to set icon instead of text
    QPixmap pixmap(iconText);
    if (!pixmap.isNull()) {
        btn->setIcon(QIcon(pixmap));
        btn->setIconSize(QSize(40, 40)); // Adjust icon size
    } else {
        btn->setText(iconText); // Fallback to text (e.g. for back/create buttons if they are still emojis)
    }
    
    btn->setFixedSize(90, 80);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setCheckable(true); 
    btn->setProperty("barColor", colorBar); 
    btn->setProperty("pageIndex", pageIndex);  // 保存页面索引，用于高亮选中状态

    if (isBackBtn) {
        btn->setObjectName("BackButton");
        // For 'Back' button, use image if available
        if (iconText == ":/image/Frame 1.png") {
             // btn->setText("🔙"); // Removed text fallback
             // btn->setIcon(QIcon()); // Clear icon if any
        }
        connect(btn, &QToolButton::clicked, this, &PharmQCS::onBackToHome);
    }
    // Special buttons for Recipe Page (sub-menu)
    else if (pageIndex == -98) {
        // "新建配方"按钮
        // Assuming emojis for now, can be updated to images later
        btn->setObjectName("NewRecipeButton");
        /*if (iconText == "➕") {
             btn->setText("➕");
             btn->setIcon(QIcon());
        }*/
        connect(btn, &QToolButton::clicked, this, [=]() {
            if (m_recipePage) {
                m_recipePage->newRecipe();
            }
        });
    }
    else if (pageIndex == -96) {
        // "当前配方"
        btn->setObjectName("CurrentRecipeButton");
        /*if (iconText == "📋") {
             btn->setText("📋");
             btn->setIcon(QIcon());
        }*/
        connect(btn, &QToolButton::clicked, this, &PharmQCS::onRestoreCurrentRecipe);
    }
    else if (pageIndex == -95) {
        // "打印配方"按钮
        btn->setObjectName("PrintRecipeButton");
        /*if (iconText == "🖨️") {
             btn->setText("🖨️");
             btn->setIcon(QIcon());
        }*/
        connect(btn, &QToolButton::clicked, this, [=]() {
            if (m_recipePage) {
                m_recipePage->onPrintRecipeClicked();
            }
        });
    }
    else {
        connect(btn, &QToolButton::clicked, this, [=]() {
            onMainMenuSelected(pageIndex);
        });
    }
    
    // Style update to support transparent background and hover effects with images
    // Note: Colors logic removed/simplified as per user request to use specific images
    // If the image is white/colored, we might not need the "barColor" logic as much, or 
    // maybe we apply it as a border/background on hover? 
    // For now, let's keep the button style simple.
    btn->setStyleSheet(
        "QToolButton {"
        "    background-color: rgba(255, 255, 255, 0.08);" // Very subtle glass background (8%)
        "    border: 1px solid rgba(255, 255, 255, 0.25);" // Stronger border (25%)
        "    border-radius: 8px;"
        "    padding: 5px;"
        "}"
        "QToolButton:hover {"
        "    background-color: rgba(255, 255, 255, 0.12);" // Slightly brighter on hover (12%)
        "    border: 1px solid rgba(255, 255, 255, 0.4);"  // Stronger border on hover (40%)
        "}"
        "QToolButton:checked {"
        "    background-color: rgba(255, 255, 255, 0.15);" // Subtle highlight when checked (15%) - improves contrast
        "    border: 1px solid rgba(255, 255, 255, 0.6);"  // Very strong border for selection (60%)
        "}"
    );

    layout->addWidget(btn);
    return container;
}

void PharmQCS::clearLayout(QLayout* layout)
{
    if (!layout) return;
    QLayoutItem* item;
    while ((item = layout->takeAt(0)) != nullptr) {
        if (item->widget()) {
            // 不删除退出登录按钮容器，因为它是成员变量
            if (item->widget() == m_logoutContainer) {
                continue;
            }
            delete item->widget();
        }
        delete item;
    }
}

void PharmQCS::onMainMenuSelected(int index)
{
    if (index == -97) {
        showRecipeListPage();
        return;
    }

    // Switch StackedWidget
    // Mapping:
    // Index -1 (MainPage) -> Stacked Index 1
    // Index 0 (Recipe)    -> Stacked Index 2
    // Index 1 (Print)     -> Stacked Index 3
    // ...
    // Formula: index + 2
    
    int stackedIndex = index + 2;
    if (stackedIndex >= 0 && stackedIndex < m_stackedWidget->count()) {
        m_stackedWidget->setCurrentIndex(stackedIndex);
        
        // 判断是否是主页面
        if (index == -1) {
            // 主页面：显示所有按钮，不显示返回按钮（主页面按钮会自动高亮）
            updateTopHeader(false);
        } else {
            // 其他页面：显示返回按钮和当前页面按钮
            updateTopHeader(true, index);
        }

        updateButtonSelection(index);
    }
}

void PharmQCS::updateButtonSelection(int selectedIndex)
{
    // 更新所有按钮的选中状态
    for (int i = 0; i < m_topLayout->count(); ++i) {
        QLayoutItem* item = m_topLayout->itemAt(i);
        if (item && item->widget()) {
            QToolButton* btn = item->widget()->findChild<QToolButton*>();
            if (btn && !btn->objectName().contains("BackButton")) {
                // 检查这个按钮对应的索引
                QVariant pageIndexVar = btn->property("pageIndex");
                if (pageIndexVar.isValid() && pageIndexVar.toInt() == selectedIndex) {
                    btn->setChecked(true);
                } else {
                    btn->setChecked(false);
                }
            }
        }
    }
    
    // 更新面包屑导航
    if (m_breadCrumb) {
        if (m_modules.contains(selectedIndex)) {
            ModuleData data = m_modules[selectedIndex];
            m_breadCrumb->setText(data.name);
        } else {
            m_breadCrumb->clear();
        }
    }
}

void PharmQCS::onBackToHome()
{
    // Switch to Main Page (主界面)
    m_stackedWidget->setCurrentIndex(1);  // MainPage is at index 1
    updateTopHeader(false);  // 显示所有导航按钮，不显示返回按钮（主页面按钮会自动高亮）
    updateButtonSelection(-1);
}

void PharmQCS::onRestoreCurrentRecipe()
{
    if (!m_recipePage) {
        return;
    }

    if (!m_recipePage->restoreLastLoadedRecipe()) {
        QMessageBox::information(this, "提示", "暂无可恢复的配方。请先打开或保存一个配方。");
        return;
    }

    m_stackedWidget->setCurrentIndex(2);
    updateTopHeader(true, 0);
    updateButtonSelection(0);
}

void PharmQCS::onLogoutClicked()
{
    // 弹出确认对话框
    QMessageBox::StandardButton reply = QMessageBox::question(
        this,
        "确认退出登录",
        "确定要退出登录吗？\n\n退出后将返回登录界面。",
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
    );

    if (reply == QMessageBox::Yes) {
        emit logoutRequested();
    }
}

void PharmQCS::initStatusBar()
{
    m_statusBar = new QWidget(this);
    m_statusBar->setFixedHeight(50);
    m_statusBar->setObjectName("StatusBar");

    QHBoxLayout* layout = new QHBoxLayout(m_statusBar);
    layout->setContentsMargins(12, 5, 12, 5);
    layout->setSpacing(6); // 进一步缩小间距
    
    // Add 20px spacing left of logo
    layout->addSpacing(20);

    m_logoLabel = new QLabel(m_statusBar);
    // Remove fixed width of 220, calculate based on image
    m_logoLabel->setFixedHeight(30); 
    m_logoLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    
    // User requested "资源 1 3.png"
    QPixmap logoPixmap(":/image/资源 1 3.png");
    if (!logoPixmap.isNull()) {
        // Scale to height 30, keep aspect ratio
        QPixmap scaledPix = logoPixmap.scaledToHeight(30, Qt::SmoothTransformation);
        m_logoLabel->setPixmap(scaledPix);
        m_logoLabel->setFixedWidth(scaledPix.width()); // Set width to exactly match image
    } else {
        m_logoLabel->setText("DT-STAR");
        m_logoLabel->setStyleSheet("color: white; font-size: 16px; font-weight: bold; font-family: Arial;");
        m_logoLabel->setFixedWidth(100); // Fallback width
    }
    layout->addWidget(m_logoLabel);

    // Add explicit spacing (40px) between header logo and "Operator" text
    layout->addSpacing(40);

    auto addSeparator = [&](QHBoxLayout* targetLayout) {
        QLabel* separator = new QLabel("|", m_statusBar);
        separator->setStyleSheet("color: #FFFFFF; font-size: 14px;");
        targetLayout->addWidget(separator);
    };

    const QString titleStyle = "color: #FFFFFF; font-size: 14px;";
    const QString valueStyle = "color: #FFFFFF; font-size: 14px; font-weight: bold;";

    auto addInfoBlock = [&](const QString& title, QLabel*& valueLabel, int width) {
        QLabel* titleLabel = new QLabel(title, m_statusBar);
        titleLabel->setStyleSheet(titleStyle);
        layout->addWidget(titleLabel);
        valueLabel = new QLabel("-", m_statusBar);
        valueLabel->setStyleSheet(valueStyle);
        valueLabel->setFixedWidth(width);
        valueLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        layout->addWidget(valueLabel);
        addSeparator(layout);
    };

    addInfoBlock("操作员:", m_userNameLabel, 110);
    addInfoBlock("权限:", m_permissionLabel, 150);
    addInfoBlock("版本:", m_versionLabel, 90);

    m_modeLabel = new QLabel("自动", m_statusBar);  // 默认显示自动
    m_modeLabel->setStyleSheet(valueStyle);
    m_modeLabel->setFixedWidth(40);
    m_modeLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    m_settingsBtn = new QToolButton(m_statusBar);
    // User requested "shezhi"
    QPixmap gearIcon(":/image/shezhi 1.png"); 
    if (!gearIcon.isNull()) {
        m_settingsBtn->setIcon(QIcon(gearIcon));
        m_settingsBtn->setIconSize(QSize(24, 24));
    } else {
        m_settingsBtn->setText("⚙");
    }
    
    m_settingsBtn->setFixedSize(32, 32);
    m_settingsBtn->setStyleSheet(R"(
        QToolButton { 
            background-color: transparent; 
            border: none; 
            padding: 0px;
            margin: 0px;
        }
        QToolButton:hover { 
            background-color: rgba(24, 144, 255, 0.1);
            border-radius: 4px;
        }
    )");
    connect(m_settingsBtn, &QToolButton::clicked, this, [=]() {
        if (m_settingsPage) {
            m_stackedWidget->setCurrentIndex(4);
            updateTopHeader(true, 2);
            updateButtonSelection(2);
        }
    });

    QHBoxLayout* modeLayout = new QHBoxLayout();
    modeLayout->setContentsMargins(0,0,0,0);
    modeLayout->setSpacing(6);
    modeLayout->addWidget(m_modeLabel);
    modeLayout->addWidget(m_settingsBtn);
    modeLayout->addStretch();

    QLabel* modeTitleLabel = new QLabel("运行模式:", m_statusBar);
    modeTitleLabel->setStyleSheet(titleStyle);
    layout->addWidget(modeTitleLabel);
    layout->addLayout(modeLayout);

    addSeparator(layout);

    QLabel* statusTitle = new QLabel("联机状态:", m_statusBar);
    statusTitle->setStyleSheet(titleStyle);
    layout->addWidget(statusTitle);

    m_connectionStatusCombo = new QComboBox(m_statusBar);
    m_connectionStatusCombo->setFixedWidth(165);
    m_connectionStatusCombo->setStyleSheet(
        "QComboBox { background-color: #3A96A8; color: #FFFFFF; border: 1px solid #2E7A8A; border-radius: 4px; padding: 3px 6px; font-size: 13px; }"
        "QComboBox:hover { background-color: #348699; }"
        "QComboBox::drop-down { border: none; width: 16px; }"
        "QComboBox::down-arrow { image: none; border-left:4px solid transparent; border-right:4px solid transparent; border-top:6px solid #FFFFFF; margin-right:2px; }"
        "QComboBox QAbstractItemView { background-color:#FFFFFF; color:#333333; border:1px solid #E8E8E8; selection-background-color:#3A96A8; selection-color:#FFFFFF; padding:2px; }"
        "QComboBox QAbstractItemView::item { padding:4px 6px; border-bottom:1px solid transparent; }"
        "QComboBox QAbstractItemView::item:hover { background-color:#F5F9FA;color: #2B2B2B;border-bottom: 1px solid #E8E8E8; }"
    );
    m_connectionStatusCombo->setEditable(false);
    layout->addWidget(m_connectionStatusCombo);

    // 面包屑隐藏
    m_breadCrumb = new QLabel(this); m_breadCrumb->hide();

    addSeparator(layout);

    m_dateTimeLabel = new QLabel(m_statusBar);
    m_dateTimeLabel->setStyleSheet("color: #FFFFFF; font-size: 16px;");
    QFontMetrics fm(m_dateTimeLabel->font());
    QString sample = QDateTime::currentDateTime().toString("yyyy年MM月dd日 HH:mm:ss");
    int minWidth = fm.horizontalAdvance(sample) + 20;
    m_dateTimeLabel->setMinimumWidth(minWidth);
    m_dateTimeLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred); // 允许扩展
    layout->addWidget(m_dateTimeLabel);

    // 将拉伸放在时间后，确保时间占据剩余空间
    // 不再在时间前添加 layout->addStretch();
}

void PharmQCS::initContentPages()
{
    // Stacked Index 0: Home Page (Logo)
    QWidget* homePage = new QWidget();
    homePage->setStyleSheet("background-color: #FFFFFF;");
    QLabel* logo = new QLabel("SOTAX PHARM QCS", homePage);
    logo->setStyleSheet("color: #333333; font-size: 40px; font-weight: bold;");
    logo->setAlignment(Qt::AlignCenter);
    QVBoxLayout* homeLayout = new QVBoxLayout(homePage);
    homeLayout->addWidget(logo);
    m_stackedWidget->addWidget(homePage);

    // Stacked Index 1: Main Page (Module -1)
    m_mainPage = new MainPage(this);
    m_stackedWidget->addWidget(m_mainPage);

    // Stacked Index 2: Recipe Page (Module 0)
    m_recipePage = new RecipePage(this);
    m_stackedWidget->addWidget(m_recipePage);

    // 连接打印配方信号
    connect(m_recipePage, &RecipePage::requestPrintRecipe, this, [=]() {
        m_stackedWidget->setCurrentIndex(3); // 切换到PrintPage
        updateTopHeader(true, 0); // 保持配方页面的导航栏状态
    });

    // Stacked Index 3: Print Page (Module 1)
    m_printPage = new PrintPage(this);
    m_stackedWidget->addWidget(m_printPage);

    // Stacked Index 4: Settings (Module 2)
    m_settingsPage = new SettingsPage(this);
    m_stackedWidget->addWidget(m_settingsPage);

    // 连接设置页面的运行模式变更信号到PharmQCS
    connect(m_settingsPage, &SettingsPage::operationModeChanged, this, &PharmQCS::setOperationMode);
    
    // 连接设置页面的运行模式变更信号到MainPage（用于UI更新）
    connect(m_settingsPage, &SettingsPage::operationModeChanged, m_mainPage, &MainPage::onOperationModeChanged);
    
    // 设置MainPage和SettingsPage的相互指针
    if (m_mainPage) {
        m_mainPage->setSettingsPage(m_settingsPage);
        // 设置SettingsPage的MainPage指针
        m_settingsPage->setMainPage(m_mainPage);
    }

    // Stacked Index 5: Service (Module 3)
    QWidget* servicePage = new QWidget();
    servicePage->setStyleSheet("background-color: #FFFFFF;");
    QVBoxLayout* serviceLayout = new QVBoxLayout(servicePage);
    QLabel* serviceLabel = new QLabel("服务界面", servicePage);
    serviceLabel->setAlignment(Qt::AlignCenter);
    serviceLabel->setStyleSheet("color: #333; font-size: 48px;");
    serviceLayout->addWidget(serviceLabel);
    m_stackedWidget->addWidget(servicePage);

    // Stacked Index 6: User Page (Module 4)
    m_userPage = new UserPage(this);
    m_stackedWidget->addWidget(m_userPage);

    // Stacked Index 7: Report Page (Module 5)
    m_reportPage = new ReportPage(this);
    
    // **重要：连接RecipePage和ReportPage，使报告页面可以访问配方数据**
    m_reportPage->setRecipePage(m_recipePage);
    
    m_stackedWidget->addWidget(m_reportPage);

    // Extra Page: Recipe List (not part of module mapping)
    m_recipeListPage = new RecipeListPage(this);
    connect(m_recipeListPage, &RecipeListPage::requestEditRecipe, this, &PharmQCS::onRecipeListEditRequested);
    m_recipeListStackIndex = m_stackedWidget->addWidget(m_recipeListPage);
}

void PharmQCS::initStyle()
{
    QString qss = R"(
        QWidget#TopHeader {
            background-color: #3A96A8; 
        }
        
        QWidget#StatusBar {
            background-color: #7DB8C4;
        }

        /* 内容区域背景设为浅蓝色 */
        QStackedWidget {
            background-color: #F5F7FA;
        }

        QToolButton {
            background-color: #7DB8C4;
            border: 1px solid #8DC5D0;
            border-radius: 10px;
            color: #333;
            font-size: 32px;
            padding: 5px;
        }

        QToolButton:hover {
            background-color: #CEEFF5;
        }
        
        QToolButton:checked {
             background-color: #DFFAFF;
        }

        QToolButton#BackButton {
            background-color: #CEEFF5;
        }
    )";
    this->setStyleSheet(qss);
}

void PharmQCS::updateDateTime()
{
    QDateTime now = QDateTime::currentDateTime();
    m_dateTimeLabel->setText(now.toString("yyyy年MM月dd日 HH:mm:ss"));
    updateStatusBar();
}

void PharmQCS::updateStatusBar()
{
    // 更新登录者名称
    if (!m_userInfo.username.isEmpty()) {
        m_userNameLabel->setText(m_userInfo.username);
    } else {
        m_userNameLabel->setText("-");
    }

    // 更新权限等级
    if (!m_userInfo.roleNames.isEmpty()) {
        m_permissionLabel->setText(m_userInfo.roleNames.join(", "));
    } else {
        m_permissionLabel->setText("-");
    }

    // 更新当前模式
    m_modeLabel->setText(getCurrentMode());

    // 更新软件版本
    m_versionLabel->setText(getSoftwareVersion());

    // 更新联机状态下拉框
    if (m_connectionStatusCombo) {
        // 获取所有状态
        bool networkStatus = getNetworkStatus();
        bool starDStatus = getStarDStatus();
        bool masStatus = getMasStatus();
        bool pressStatus = getPressStatus();
        bool printerStatus = getPrinterStatus();
        
        // 计算联机数量
        int connectedCount = 0;
        if (networkStatus) connectedCount++;
        if (starDStatus) connectedCount++;
        if (masStatus) connectedCount++;
        if (pressStatus) connectedCount++;
        if (printerStatus) connectedCount++;
        
        // 清空并重新填充下拉框
        m_connectionStatusCombo->clear();
        
        // 第一项：汇总信息（作为当前显示文本）
        QString summaryText = QString("联机状态 (%1/5)").arg(connectedCount);
        m_connectionStatusCombo->addItem(summaryText);
        
        // 其他项：详细状态
        QString networkText = QString("局域网: %1").arg(networkStatus ? "已联机" : "未联机");
        QString starDText = QString("StarD: %1").arg(starDStatus ? "已联机" : "未联机");
        QString masText = QString("MAS: %1").arg(masStatus ? "已联机" : "未联机");
        QString pressText = QString("压片机: %1").arg(pressStatus ? "已联机" : "未联机");
        QString printerText = QString("打印机: %1").arg(printerStatus ? "已联机" : "未联机");
        
        m_connectionStatusCombo->addItem(networkText);
        m_connectionStatusCombo->addItem(starDText);
        m_connectionStatusCombo->addItem(masText);
        m_connectionStatusCombo->addItem(pressText);
        m_connectionStatusCombo->addItem(printerText);
        
        // 设置当前显示为汇总信息（第一项）
        m_connectionStatusCombo->setCurrentIndex(0);
    }
}

QString PharmQCS::getSoftwareVersion() const
{
    return "V1.0.0";
}

QString PharmQCS::getCurrentMode() const
{
    return m_currentMode;
}

bool PharmQCS::getNetworkStatus() const
{
    // TODO: 根据实际网络检测结果返回
    return true; // 目前默认局域网在线
}

bool PharmQCS::getStarDStatus() const
{
    // TODO: 替换为真实的 StarD 状态检测
    return false;
}

bool PharmQCS::getMasStatus() const
{
    // 将 MAS 状态与 Modbus 连接保持一致
    if (m_mainPage) {
        return m_mainPage->isModbusConnected();
    }
    return false;
}

bool PharmQCS::getPressStatus() const
{
    // TODO: 替换为真实的压片机状态检测
    return false;
}

bool PharmQCS::getPrinterStatus() const
{
    // TODO: 替换为真实的打印机状态检测
    return false;
}


void PharmQCS::showRecipeListPage()
{
    if (!m_recipeListPage || m_recipeListStackIndex < 0) {
        return;
    }

    m_recipeListPage->refreshRecipes();
    m_stackedWidget->setCurrentIndex(m_recipeListStackIndex);
    updateTopHeader(true, 0);
    updateButtonSelection(-97);
}

void PharmQCS::onRecipeListEditRequested(const QString& filePath)
{
    if (!m_recipePage || filePath.isEmpty()) {
        return;
    }

    if (m_recipePage->loadRecipeFromFilePath(filePath)) {
        m_stackedWidget->setCurrentIndex(2);
        updateTopHeader(true, 0);
        updateButtonSelection(0);
    }
}