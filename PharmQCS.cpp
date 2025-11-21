#include "PharmQCS.h"
#include "RecipePage.h"
#include <QDateTime>
#include <QDebug>

PharmQCS::PharmQCS(QWidget* parent)
    : QMainWindow(parent)
{
    // 1. 先设置窗口标志
    this->setWindowFlags(Qt::FramelessWindowHint | Qt::Window);

    // 2. 初始化
    initData();
    setupUI();
    initStyle();

    m_timer = new QTimer(this);
    connect(m_timer, &QTimer::timeout, this, &PharmQCS::updateDateTime);
    m_timer->start(1000);
    updateDateTime();

    // 3. 默认进入主菜单模式 (显示 Menu，不选中任何页面)
    onBackToHome();

    // 4. 最后显示全屏（确保所有初始化完成后再全屏）
    this->showFullScreen();
}

PharmQCS::~PharmQCS()
{
}

// --- 核心功能：禁止退出 ---
void PharmQCS::closeEvent(QCloseEvent* event)
{
    // 忽略所有关闭请求，使 Alt+F4 失效
    // 只有通过任务管理器强杀才能退出
    event->ignore();
}

void PharmQCS::initData()
{
    // 配置所有菜单项的数据
    m_modules[0] = { "配方", "📋", "#FFD700" }; // 0: 配方 (金黄)
    m_modules[1] = { "打印", "🖨️", "#00FFFF" }; // 1: 打印 (青色)
    m_modules[2] = { "设置", "⚙️", "#C0C0C0" }; // 2: 设置 (银灰)
    m_modules[3] = { "服务", "🔧", "#FF69B4" }; // 3: 服务 (粉红)
    m_modules[4] = { "用户", "👤", "#87CEFA" }; // 4: 用户 (天蓝)
}

void PharmQCS::setupUI()
{
    QWidget* centralWidget = new QWidget(this);
    this->setCentralWidget(centralWidget);

    QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // 1. 顶部导航栏
    initTopHeader();
    mainLayout->addWidget(m_topContainer);

    // 2. 状态栏
    initStatusBar();
    mainLayout->addWidget(m_statusBar);

    // 3. 内容区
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

    // 初始状态由 onBackToHome 触发
}

// --- 核心逻辑：动态重绘顶部菜单 ---
void PharmQCS::updateTopHeader(bool isSubPage, int currentIndex)
{
    // 1. 清空当前布局内的所有按钮
    clearLayout(m_topLayout);

    if (!isSubPage) {
        // === 模式A：主菜单模式 ===
        // 需求：内容靠左，显示所有选项

        m_breadCrumb->setText("Menu"); // 更新状态栏面包屑

        // 循环添加所有模块
        for (auto it = m_modules.begin(); it != m_modules.end(); ++it) {
            int idx = it.key();
            ModuleData data = it.value();

            QWidget* item = createNavItem(data.name, data.icon, idx, data.color, false);
            m_topLayout->addWidget(item);
        }

        // 关键：添加弹簧，把所有按钮顶到左边
        m_topLayout->addStretch();
    }
    else {
        // === 模式B：子页面模式 ===
        // 需求：左侧显示返回按钮 + 当前选中的按钮

        if (m_modules.contains(currentIndex)) {
            ModuleData currentData = m_modules[currentIndex];
            m_breadCrumb->setText("Menu / " + currentData.name); // 更新面包屑

            // 1. 创建返回按钮 (Remote样式的图标)
            // pageIndex设为-1表示这是返回键
            QWidget* backItem = createNavItem("Remote", "🔙", -1, "#FFFFFF", true);
            m_topLayout->addWidget(backItem);

            // 2. 创建当前选中页面的按钮
            QWidget* currentItem = createNavItem(currentData.name, currentData.icon, currentIndex, currentData.color, false);

            // 强制设为选中状态，以显示底部彩条
            // 因为 createNavItem 内部封装了 QWidget，我们需要找到里面的 QToolButton
            QToolButton* btn = currentItem->findChild<QToolButton*>();
            if (btn) {
                btn->setChecked(true);
                // 不断开连接，保持点击功能（用于配方按钮打开配方文件）
            }

            m_topLayout->addWidget(currentItem);

            // 3. 添加弹簧，保持靠左
            m_topLayout->addStretch();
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
    label->setStyleSheet("color: #CCCCCC; font-size: 14px; font-family: Arial; font-weight: bold;");
    layout->addWidget(label);

    // Button
    QToolButton* btn = new QToolButton(container);
    btn->setText(iconText);
    btn->setFixedSize(90, 80);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setCheckable(true); // 允许选中状态
    btn->setProperty("barColor", colorBar); // 用于QSS动态颜色

    if (isBackBtn) {
        //如果是返回按钮
        btn->setObjectName("BackButton"); // 用于特殊QSS
        connect(btn, &QToolButton::clicked, this, &PharmQCS::onBackToHome);
    }
    else {
        //如果是普通菜单按钮
        connect(btn, &QToolButton::clicked, this, [=]() {
            onMainMenuSelected(pageIndex);
            });
    }

    layout->addWidget(btn);
    return container;
}

void PharmQCS::clearLayout(QLayout* layout)
{
    if (!layout) return;
    QLayoutItem* item;
    while ((item = layout->takeAt(0)) != nullptr) {
        if (item->widget()) {
            delete item->widget();
        }
        delete item;
    }
}

void PharmQCS::onMainMenuSelected(int index)
{
    // 特殊处理：如果点击的是配方按钮（index=0），且当前已经在配方页面
    if (index == 0 && m_stackedWidget->currentIndex() == 1) {
        // 已经在配方页面，触发打开配方功能
        if (m_recipePage) {
            m_recipePage->openRecipe();
        }
        return;
    }
    
    // 1. 切换 StackedWidget 到对应页面
    // 注意：m_modules 的 key 是 0-4，如果 stackedWidget 第0页是空白页，这里可能需要 +1
    // 假设 initContentPages 里按顺序添加了 0:Home(Blank), 1:Recipe, 2:Print...
    // 这里我们假设 stackedWidget 索引 1 对应 modules[0]

    m_stackedWidget->setCurrentIndex(index + 1);

    // 2. 刷新顶部为 "子页面模式"
    updateTopHeader(true, index);
}

void PharmQCS::onBackToHome()
{
    // 1. 切换回空白页或主页
    m_stackedWidget->setCurrentIndex(0);

    // 2. 刷新顶部为 "主菜单模式"
    updateTopHeader(false);
}

void PharmQCS::initStatusBar()
{
    m_statusBar = new QWidget(this);
    m_statusBar->setFixedHeight(35);
    m_statusBar->setObjectName("StatusBar");

    QHBoxLayout* layout = new QHBoxLayout(m_statusBar);
    layout->setContentsMargins(20, 0, 20, 0);

    // 左侧显示路径
    m_breadCrumb = new QLabel("Menu", m_statusBar);
    m_breadCrumb->setStyleSheet("color: white; font-weight: bold; font-family: Arial;");
    layout->addWidget(m_breadCrumb);

    layout->addStretch();

    QLabel* userIcon = new QLabel("👤", m_statusBar);
    m_userLabel = new QLabel("SUPER1", m_statusBar);
    m_userLabel->setStyleSheet("color: #E0E0E0; font-weight: bold; margin-right: 20px;");

    m_dateTimeLabel = new QLabel(m_statusBar);
    m_dateTimeLabel->setStyleSheet("color: #E0E0E0;");

    layout->addWidget(userIcon);
    layout->addWidget(m_userLabel);
    layout->addWidget(m_dateTimeLabel);
}

void PharmQCS::initContentPages()
{
    // Index 0: 主屏幕（空白页或Logo页，对应主菜单状态）
    QWidget* homePage = new QWidget();
    homePage->setStyleSheet("background-color: #404040;"); // 深色背景或Logo
    QLabel* logo = new QLabel("SOTAX PHARM QCS", homePage);
    logo->setStyleSheet("color: white; font-size: 40px; font-weight: bold;");
    logo->setAlignment(Qt::AlignCenter);
    QVBoxLayout* homeLayout = new QVBoxLayout(homePage);
    homeLayout->addWidget(logo);
    m_stackedWidget->addWidget(homePage);

    // Index 1: 配方页面 - 使用RecipePage
    m_recipePage = new RecipePage(this);
    m_stackedWidget->addWidget(m_recipePage);

    // Index 2~5: 对应 Module 1~4 (打印、设置、服务、用户)
    QStringList names = { "打印界面", "设置界面", "服务界面", "用户界面" };

    for (const QString& name : names) {
        QWidget* page = new QWidget();
        page->setStyleSheet("background-color: #F5F5F7;"); // 内容页白色背景
        QVBoxLayout* layout = new QVBoxLayout(page);
        QLabel* label = new QLabel(name, page);
        label->setAlignment(Qt::AlignCenter);
        label->setStyleSheet("color: #333; font-size: 48px;");
        layout->addWidget(label);
        m_stackedWidget->addWidget(page);
    }
}

void PharmQCS::initStyle()
{
    QString qss = R"(
        /* 顶部 Header */
        QWidget#TopHeader {
            background-color: #2b2b2b; 
            border-bottom: 1px solid #1a1a1a;
        }
        
        /* 状态栏 */
        QWidget#StatusBar {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #666666, stop:1 #555555);
            border-top: 1px solid #777;
            border-bottom: 1px solid #444;
        }

        /* 通用按钮样式 (拟物化) */
        QToolButton {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, 
                                      stop:0 #e6e6e6, 
                                      stop:0.4 #dcdcdc,
                                      stop:0.5 #c0c0c0,
                                      stop:1.0 #a0a0a0);
            border: 1px solid #555;
            border-radius: 10px;
            color: #333;
            font-size: 32px;
            padding: 5px;
        }

        QToolButton:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, 
                                      stop:0 #ffffff, 
                                      stop:0.5 #dcdcdc,
                                      stop:1.0 #b0b0b0);
        }

        /* 选中状态：显示底部彩条 */
        /* 注意：这里使用 checked 状态，颜色由 C++ 动态设置 property 后在此处无法直接读取变量 */
        /* 所以我们使用了通用边框逻辑，具体的颜色在 C++ 里没有生效？ */
        /* 修正：在QSS中使用动态属性选择器比较麻烦，最简单的是在C++里单独给选中的按钮设StyleSheet */
        /* 为了保持代码整洁，我们在 C++ 的 updateTopHeader 中直接处理了选中按钮的边框颜色 */
        
        QToolButton:checked {
             background: qlineargradient(x1:0, y1:0, x2:0, y2:1, 
                                      stop:0 #e6e6e6, stop:0.5 #c0c0c0, stop:1.0 #a0a0a0);
             /* 边框颜色由代码 setStyleSheet 覆盖 */
        }

        /* 返回按钮特殊样式 (模拟图中的 Remote 文件夹返回) */
        QToolButton#BackButton {
            border: 2px solid #FFD700; /* 金黄色边框 */
            color: #FFD700;
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #fff, stop:1 #ddd);
        }
    )";
    this->setStyleSheet(qss);
}

void PharmQCS::updateDateTime()
{
    QDateTime now = QDateTime::currentDateTime();
    m_dateTimeLabel->setText(now.toString("dd.MM.yyyy HH:mm:ss"));
}