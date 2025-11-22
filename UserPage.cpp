#include "UserPage.h"
#include <QHeaderView>
#include <QDebug>
#include <QTimer>
#include <QGraphicsDropShadowEffect>

UserPage::UserPage(QWidget* parent)
    : QWidget(parent)
    , m_dbManager(nullptr)
{
    // 创建数据库管理器实例
    m_dbManager = new DatabaseManager(this);
    if (!m_dbManager->initDatabase()) {
        qCritical() << "Failed to initialize database in UserPage";
    }

    setupUI();
    initStyle();

    // 延迟加载数据，确保UI完全初始化
    QTimer::singleShot(100, this, [this]() {
        refreshGroupList();
        refreshUserList();
        });
}

UserPage::~UserPage()
{
}

void UserPage::setupUI()
{
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(24, 24, 24, 24);
    mainLayout->setSpacing(20);

    // 创建标签页
    m_tabWidget = new QTabWidget(this);
    m_tabWidget->setObjectName("UserPageTabs");

    // 添加阴影效果
    QGraphicsDropShadowEffect* shadow = new QGraphicsDropShadowEffect(this);
    shadow->setBlurRadius(20);
    shadow->setColor(QColor(0, 0, 0, 30));
    shadow->setOffset(0, 4);
    m_tabWidget->setGraphicsEffect(shadow);

    setupGroupTab();
    setupUserTab();

    mainLayout->addWidget(m_tabWidget);
}

void UserPage::setupGroupTab()
{
    m_groupTab = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(m_groupTab);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(20);

    // 标题区域
    QLabel* titleLabel = new QLabel("群组管理", m_groupTab);
    titleLabel->setObjectName("PageTitle");
    layout->addWidget(titleLabel);

    // 搜索框区域
    QWidget* searchWidget = new QWidget(m_groupTab);
    searchWidget->setObjectName("SearchWidget");
    QHBoxLayout* searchLayout = new QHBoxLayout(searchWidget);
    searchLayout->setContentsMargins(20, 16, 20, 16);
    searchLayout->setSpacing(12);

    // 搜索图标标签
    QLabel* searchIcon = new QLabel("🔍", searchWidget);
    searchIcon->setObjectName("SearchIcon");
    searchLayout->addWidget(searchIcon);

    m_groupSearchEdit = new QLineEdit(searchWidget);
    m_groupSearchEdit->setObjectName("SearchEdit");
    m_groupSearchEdit->setPlaceholderText("输入群组名称、代码或描述进行搜索...");
    m_groupSearchEdit->setClearButtonEnabled(true);
    searchLayout->addWidget(m_groupSearchEdit);

    QPushButton* refreshBtn = new QPushButton("🔄 刷新", searchWidget);
    refreshBtn->setObjectName("RefreshButton");
    refreshBtn->setFixedSize(100, 44);
    refreshBtn->setCursor(Qt::PointingHandCursor);
    searchLayout->addWidget(refreshBtn);

    layout->addWidget(searchWidget);

    // 统计信息
    m_groupStatsLabel = new QLabel(m_groupTab);
    m_groupStatsLabel->setObjectName("StatsLabel");
    layout->addWidget(m_groupStatsLabel);

    // 群组列表表格
    m_groupTable = new QTableWidget(m_groupTab);
    m_groupTable->setObjectName("GroupTable");
    m_groupTable->setColumnCount(4);
    m_groupTable->setHorizontalHeaderLabels(QStringList() << "ID" << "角色代码" << "角色名称" << "描述");
    m_groupTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_groupTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_groupTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_groupTable->setAlternatingRowColors(true);
    m_groupTable->verticalHeader()->setVisible(false);
    m_groupTable->horizontalHeader()->setStretchLastSection(true);
    m_groupTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_groupTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    m_groupTable->setShowGrid(true);

    layout->addWidget(m_groupTable);

    // 连接信号
    connect(m_groupSearchEdit, &QLineEdit::textChanged, this, &UserPage::onGroupSearchTextChanged);
    connect(refreshBtn, &QPushButton::clicked, this, &UserPage::refreshGroupList);

    m_tabWidget->addTab(m_groupTab, "👥 群组管理");
}

void UserPage::setupUserTab()
{
    m_userTab = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(m_userTab);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(20);

    // 标题区域
    QLabel* titleLabel = new QLabel("用户管理", m_userTab);
    titleLabel->setObjectName("PageTitle");
    layout->addWidget(titleLabel);

    // 搜索框区域
    QWidget* searchWidget = new QWidget(m_userTab);
    searchWidget->setObjectName("SearchWidget");
    QHBoxLayout* searchLayout = new QHBoxLayout(searchWidget);
    searchLayout->setContentsMargins(20, 16, 20, 16);
    searchLayout->setSpacing(12);

    // 搜索图标标签
    QLabel* searchIcon = new QLabel("🔍", searchWidget);
    searchIcon->setObjectName("SearchIcon");
    searchLayout->addWidget(searchIcon);

    m_userSearchEdit = new QLineEdit(searchWidget);
    m_userSearchEdit->setObjectName("SearchEdit");
    m_userSearchEdit->setPlaceholderText("输入用户名、姓名、工号或部门进行搜索...");
    m_userSearchEdit->setClearButtonEnabled(true);
    searchLayout->addWidget(m_userSearchEdit);

    QPushButton* refreshBtn = new QPushButton("🔄 刷新", searchWidget);
    refreshBtn->setObjectName("RefreshButton");
    refreshBtn->setFixedSize(100, 44);
    refreshBtn->setCursor(Qt::PointingHandCursor);
    searchLayout->addWidget(refreshBtn);

    layout->addWidget(searchWidget);

    // 统计信息
    m_userStatsLabel = new QLabel(m_userTab);
    m_userStatsLabel->setObjectName("StatsLabel");
    layout->addWidget(m_userStatsLabel);

    // 用户列表表格
    m_userTable = new QTableWidget(m_userTab);
    m_userTable->setObjectName("UserTable");
    m_userTable->setColumnCount(8);
    m_userTable->setHorizontalHeaderLabels(QStringList()
        << "ID" << "用户名" << "姓名" << "工号" << "部门"
        << "角色" << "状态" << "最后登录");
    m_userTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_userTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_userTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_userTable->setAlternatingRowColors(true);
    m_userTable->verticalHeader()->setVisible(false);
    m_userTable->horizontalHeader()->setStretchLastSection(true);
    m_userTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_userTable->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Stretch);
    m_userTable->setShowGrid(true);

    layout->addWidget(m_userTable);

    // 连接信号
    connect(m_userSearchEdit, &QLineEdit::textChanged, this, &UserPage::onUserSearchTextChanged);
    connect(refreshBtn, &QPushButton::clicked, this, &UserPage::refreshUserList);

    m_tabWidget->addTab(m_userTab, "👤 用户管理");
}

void UserPage::populateGroupTable(const QString& keyword)
{
    if (!m_dbManager) {
        qWarning() << "DatabaseManager is null";
        return;
    }

    QList<QVariantMap> roles = m_dbManager->searchRoles(keyword);

    m_groupTable->setRowCount(roles.size());

    for (int i = 0; i < roles.size(); ++i) {
        const QVariantMap& role = roles[i];

        m_groupTable->setItem(i, 0, new QTableWidgetItem(QString::number(role["id"].toInt())));
        m_groupTable->setItem(i, 1, new QTableWidgetItem(role["role_code"].toString()));
        m_groupTable->setItem(i, 2, new QTableWidgetItem(role["role_name"].toString()));
        m_groupTable->setItem(i, 3, new QTableWidgetItem(role["description"].toString()));

        // 设置文本对齐
        m_groupTable->item(i, 0)->setTextAlignment(Qt::AlignCenter);
        m_groupTable->item(i, 1)->setTextAlignment(Qt::AlignCenter);
    }

    // 更新统计信息
    m_groupStatsLabel->setText(QString("共找到 <b>%1</b> 个群组").arg(roles.size()));

    // 调整列宽
    m_groupTable->resizeColumnsToContents();
}

void UserPage::populateUserTable(const QString& keyword)
{
    if (!m_dbManager) {
        qWarning() << "DatabaseManager is null";
        return;
    }

    QList<QVariantMap> users = m_dbManager->getUserList(keyword);

    m_userTable->setRowCount(users.size());

    int activeCount = 0;
    int lockedCount = 0;

    for (int i = 0; i < users.size(); ++i) {
        const QVariantMap& user = users[i];

        m_userTable->setItem(i, 0, new QTableWidgetItem(QString::number(user["id"].toInt())));
        m_userTable->setItem(i, 1, new QTableWidgetItem(user["username"].toString()));
        m_userTable->setItem(i, 2, new QTableWidgetItem(user["real_name"].toString()));
        m_userTable->setItem(i, 3, new QTableWidgetItem(user["employee_id"].toString()));
        m_userTable->setItem(i, 4, new QTableWidgetItem(user["department"].toString()));
        m_userTable->setItem(i, 5, new QTableWidgetItem(user["roles"].toString()));

        // 状态列 - 添加彩色标签
        QString status;
        QColor statusColor;
        if (user["is_locked"].toBool()) {
            status = "🔒 已锁定";
            statusColor = QColor(255, 77, 79);
            lockedCount++;
        }
        else if (!user["is_active"].toBool()) {
            status = "⭕ 已禁用";
            statusColor = QColor(250, 173, 20);
        }
        else {
            status = "✅ 正常";
            statusColor = QColor(82, 196, 26);
            activeCount++;
        }

        QTableWidgetItem* statusItem = new QTableWidgetItem(status);
        statusItem->setForeground(QBrush(statusColor));
        statusItem->setFont(QFont("", -1, QFont::Bold));
        m_userTable->setItem(i, 6, statusItem);

        // 最后登录时间
        QString lastLogin = user["last_login"].toString();
        if (lastLogin.isEmpty()) {
            lastLogin = "从未登录";
        }
        m_userTable->setItem(i, 7, new QTableWidgetItem(lastLogin));

        // 设置文本对齐
        m_userTable->item(i, 0)->setTextAlignment(Qt::AlignCenter);
        m_userTable->item(i, 3)->setTextAlignment(Qt::AlignCenter);
        m_userTable->item(i, 6)->setTextAlignment(Qt::AlignCenter);
    }

    // 更新统计信息
    m_userStatsLabel->setText(QString("共找到 <b>%1</b> 个用户 | 活跃: <span style='color: #52C41A;'><b>%2</b></span> | 锁定: <span style='color: #FF4D4F;'><b>%3</b></span>")
        .arg(users.size()).arg(activeCount).arg(lockedCount));

    // 调整列宽
    m_userTable->resizeColumnsToContents();
}

void UserPage::onGroupSearchTextChanged(const QString& text)
{
    populateGroupTable(text);
}

void UserPage::onUserSearchTextChanged(const QString& text)
{
    populateUserTable(text);
}

void UserPage::refreshGroupList()
{
    m_groupSearchEdit->clear();
    populateGroupTable("");
}

void UserPage::refreshUserList()
{
    m_userSearchEdit->clear();
    populateUserTable("");
}

void UserPage::initStyle()
{
    setStyleSheet(R"(
        /* ==================== 全局样式 ==================== */
        QWidget {
            font-family: "Microsoft YaHei UI", "Segoe UI", Arial, sans-serif;
        }
        
        /* ==================== 页面标题 ==================== */
        QLabel#PageTitle {
            font-size: 24px;
            font-weight: bold;
            color: #1A1A1A;
            padding: 8px 0;
        }
        
        /* ==================== 统计标签 ==================== */
        QLabel#StatsLabel {
            font-size: 14px;
            color: #666666;
            padding: 8px 12px;
            background-color: #F8F9FA;
            border-radius: 6px;
            border-left: 4px solid #1890FF;
        }
        
        /* ==================== 搜索容器 ==================== */
        QWidget#SearchWidget {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #FFFFFF, stop:1 #F8F9FA);
            border: 1px solid #E0E0E0;
            border-radius: 10px;
        }
        
        /* ==================== 搜索图标 ==================== */
        QLabel#SearchIcon {
            font-size: 20px;
            padding: 0 4px;
        }
        
        /* ==================== 标签页样式 ==================== */
        QTabWidget#UserPageTabs {
            background-color: transparent;
            border: none;
        }
        
        QTabWidget#UserPageTabs::pane {
            border: 1px solid #E0E0E0;
            background-color: #FFFFFF;
            border-radius: 12px;
            padding: 0;
        }
        
        QTabBar::tab {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #F5F5F5, stop:1 #E8E8E8);
            color: #666666;
            padding: 14px 28px;
            margin-right: 4px;
            border-top-left-radius: 10px;
            border-top-right-radius: 10px;
            font-size: 15px;
            font-weight: 600;
            min-width: 140px;
            border: 1px solid #D9D9D9;
            border-bottom: none;
        }
        
        QTabBar::tab:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #E6F7FF, stop:1 #D6EBFF);
            color: #1890FF;
            transform: translateY(-2px);
        }
        
        QTabBar::tab:selected {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #FFFFFF, stop:1 #FAFAFA);
            color: #1890FF;
            font-weight: 700;
            border: 2px solid #1890FF;
            border-bottom: 2px solid #FFFFFF;
            margin-bottom: -1px;
        }
        
        /* ==================== 搜索框 ==================== */
        QLineEdit#SearchEdit {
            min-height: 44px;
            border: 2px solid transparent;
            border-radius: 8px;
            padding: 10px 16px;
            background-color: #FFFFFF;
            font-size: 14px;
            color: #1A1A1A;
            selection-background-color: #1890FF;
            selection-color: #FFFFFF;
        }
        
        QLineEdit#SearchEdit:hover {
            border-color: #91D5FF;
            background-color: #F0F9FF;
        }
        
        QLineEdit#SearchEdit:focus {
            border-color: #1890FF;
            background-color: #FFFFFF;
            outline: none;
        }
        
        /* ==================== 刷新按钮 ==================== */
        QPushButton#RefreshButton {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #FFFFFF, stop:1 #F5F5F5);
            color: #595959;
            border: 2px solid #D9D9D9;
            border-radius: 8px;
            font-size: 14px;
            font-weight: 600;
            padding: 10px 20px;
        }
        
        QPushButton#RefreshButton:hover {
            color: #1890FF;
            border-color: #1890FF;
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #F0F9FF, stop:1 #E6F7FF);
        }
        
        QPushButton#RefreshButton:pressed {
            color: #FFFFFF;
            border-color: #096DD9;
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #40A9FF, stop:1 #1890FF);
        }
        
        /* ==================== 表格样式 ==================== */
        QTableWidget#GroupTable, QTableWidget#UserTable {
            border: 1px solid #E0E0E0;
            border-radius: 10px;
            background-color: #FFFFFF;
            gridline-color: #F0F0F0;
            font-size: 14px;
            selection-background-color: #E6F7FF;
            selection-color: #1890FF;
        }
        
        QTableWidget#GroupTable::item, QTableWidget#UserTable::item {
            padding: 12px 8px;
            color: #1A1A1A;
            border-bottom: 1px solid #F5F5F5;
        }
        
        QTableWidget#GroupTable::item:selected, QTableWidget#UserTable::item:selected {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                stop:0 #E6F7FF, stop:1 #BAE7FF);
            color: #096DD9;
            font-weight: 600;
        }
        
        QTableWidget#GroupTable::item:hover, QTableWidget#UserTable::item:hover {
            background-color: #F5F5F5;
        }
        
        QTableWidget#GroupTable::item:alternate, QTableWidget#UserTable::item:alternate {
            background-color: #FAFAFA;
        }
        
        /* ==================== 表头样式 ==================== */
        QHeaderView::section {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #FAFAFA, stop:1 #F0F0F0);
            color: #262626;
            font-size: 14px;
            font-weight: 700;
            padding: 14px 12px;
            border: none;
            border-right: 1px solid #E8E8E8;
            border-bottom: 2px solid #1890FF;
            text-transform: uppercase;
            letter-spacing: 0.5px;
        }
        
        QHeaderView::section:first {
            border-top-left-radius: 10px;
        }
        
        QHeaderView::section:last {
            border-right: none;
            border-top-right-radius: 10px;
        }
        
        QHeaderView::section:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #E6F7FF, stop:1 #D6EBFF);
            color: #1890FF;
        }
        
        /* ==================== 滚动条样式 ==================== */
        QScrollBar:vertical {
            border: none;
            background-color: #F5F5F5;
            width: 10px;
            border-radius: 5px;
            margin: 0;
        }
        
        QScrollBar::handle:vertical {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                stop:0 #BFBFBF, stop:1 #8C8C8C);
            border-radius: 5px;
            min-height: 30px;
        }
        
        QScrollBar::handle:vertical:hover {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                stop:0 #40A9FF, stop:1 #1890FF);
        }
        
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            border: none;
            background: none;
            height: 0px;
        }
        
        QScrollBar:horizontal {
            border: none;
            background-color: #F5F5F5;
            height: 10px;
            border-radius: 5px;
            margin: 0;
        }
        
        QScrollBar::handle:horizontal {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #BFBFBF, stop:1 #8C8C8C);
            border-radius: 5px;
            min-width: 30px;
        }
        
        QScrollBar::handle:horizontal:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #40A9FF, stop:1 #1890FF);
        }
        
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
            border: none;
            background: none;
            width: 0px;
        }
    )");
}