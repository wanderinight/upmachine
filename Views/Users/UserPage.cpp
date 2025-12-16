#include "UserPage.h"
#include <QHeaderView>
#include <QDebug>
#include <QTimer>
#include <QGroupBox>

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
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(20);

    // 创建标签页
    m_tabWidget = new QTabWidget(this);
    m_tabWidget->setObjectName("UserPageTabs");

    setupGroupTab();
    setupUserTab();

    mainLayout->addWidget(m_tabWidget);
}

void UserPage::setupGroupTab()
{
    m_groupTab = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(m_groupTab);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(20);

    // 搜索区域 - 使用 QGroupBox
    QGroupBox* searchGroup = new QGroupBox("搜索", m_groupTab);
    QHBoxLayout* searchLayout = new QHBoxLayout(searchGroup);
    searchLayout->setSpacing(12);

    m_groupSearchEdit = new QLineEdit(searchGroup);
    m_groupSearchEdit->setPlaceholderText("输入群组名称、代码或描述进行搜索...");
    m_groupSearchEdit->setClearButtonEnabled(true);
    searchLayout->addWidget(m_groupSearchEdit);

    QPushButton* refreshBtn = new QPushButton("刷新", searchGroup);
    refreshBtn->setFixedSize(100, 40);
    searchLayout->addWidget(refreshBtn);

    layout->addWidget(searchGroup);

    // 统计信息
    m_groupStatsLabel = new QLabel(m_groupTab);
    layout->addWidget(m_groupStatsLabel);

    // 群组列表表格 - 使用 QGroupBox
    QGroupBox* tableGroup = new QGroupBox("群组列表", m_groupTab);
    QVBoxLayout* tableLayout = new QVBoxLayout(tableGroup);
    
    m_groupTable = new QTableWidget(tableGroup);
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

    tableLayout->addWidget(m_groupTable);
    layout->addWidget(tableGroup);

    // 连接信号
    connect(m_groupSearchEdit, &QLineEdit::textChanged, this, &UserPage::onGroupSearchTextChanged);
    connect(refreshBtn, &QPushButton::clicked, this, &UserPage::refreshGroupList);

    m_tabWidget->addTab(m_groupTab, "群组管理");
}

void UserPage::setupUserTab()
{
    m_userTab = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(m_userTab);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(20);

    // 搜索区域 - 使用 QGroupBox
    QGroupBox* searchGroup = new QGroupBox("搜索", m_userTab);
    QHBoxLayout* searchLayout = new QHBoxLayout(searchGroup);
    searchLayout->setSpacing(12);

    m_userSearchEdit = new QLineEdit(searchGroup);
    m_userSearchEdit->setPlaceholderText("输入用户名、姓名、工号或部门进行搜索...");
    m_userSearchEdit->setClearButtonEnabled(true);
    searchLayout->addWidget(m_userSearchEdit);

    QPushButton* refreshBtn = new QPushButton("刷新", searchGroup);
    refreshBtn->setFixedSize(100, 40);
    searchLayout->addWidget(refreshBtn);

    layout->addWidget(searchGroup);

    // 统计信息
    m_userStatsLabel = new QLabel(m_userTab);
    layout->addWidget(m_userStatsLabel);

    // 用户列表表格 - 使用 QGroupBox
    QGroupBox* tableGroup = new QGroupBox("用户列表", m_userTab);
    QVBoxLayout* tableLayout = new QVBoxLayout(tableGroup);
    
    m_userTable = new QTableWidget(tableGroup);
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

    tableLayout->addWidget(m_userTable);
    layout->addWidget(tableGroup);

    // 连接信号
    connect(m_userSearchEdit, &QLineEdit::textChanged, this, &UserPage::onUserSearchTextChanged);
    connect(refreshBtn, &QPushButton::clicked, this, &UserPage::refreshUserList);

    m_tabWidget->addTab(m_userTab, "用户管理");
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
    m_groupStatsLabel->setText(QString("共找到 %1 个群组").arg(roles.size()));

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
    m_userStatsLabel->setText(QString("共找到 %1 个用户 | 活跃: %2 | 锁定: %3")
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
        /* ==================== 整体背景设为白色 ==================== */
        QWidget {
            background-color: #FFFFFF;
        }

        /* ==================== GroupBox 样式 - 与主页面一致 ==================== */
        QGroupBox {
            font-weight: bold;
            border: 1px solid #ccc;
            border-radius: 6px;
            margin-top: 10px;
            padding-top: 15px;
            background-color: white;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top left;
            padding: 0 5px;
            left: 10px; 
        }
        
        /* ==================== 标签页样式 ==================== */
        QTabWidget#UserPageTabs {
            background-color: transparent;
            border: none;
        }
        
        QTabWidget#UserPageTabs::pane {
            border: 1px solid #ccc;
            background-color: #FFFFFF;
            border-radius: 6px;
        }
        
        QTabBar::tab {
            background-color: #f0f0f0;
            color: #333;
            padding: 10px 20px;
            margin-right: 2px;
            border-top-left-radius: 6px;
            border-top-right-radius: 6px;
            font-size: 14px;
            font-weight: bold;
            border: 1px solid #ccc;
            border-bottom: none;
        }
        
        QTabBar::tab:hover {
            background-color: #e0e0e0;
        }
        
        QTabBar::tab:selected {
            background-color: #FFFFFF;
            color: #333;
            border-bottom: 1px solid #FFFFFF;
            margin-bottom: -1px;
        }
        
        /* ==================== 标签样式 ==================== */
        QLabel {
            font-size: 14px;
            background-color: transparent;
        }
        
        /* ==================== 统计标签 ==================== */
        QLabel {
            font-size: 14px;
            color: #666;
            background-color: transparent;
        }
        
        /* ==================== 输入框样式 - 与主页面一致 ==================== */
        QLineEdit {
            padding: 5px;
            border: 1px solid #ccc;
            border-radius: 4px;
            font-size: 14px;
            background-color: white;
        }
        
        QLineEdit:focus {
            border: 1px solid #52C41A;
        }
        
        /* ==================== 按钮样式 ==================== */
        QPushButton {
            padding: 8px 16px;
            border: 1px solid #ccc;
            border-radius: 4px;
            font-size: 14px;
            background-color: #f0f0f0;
            color: #333;
        }
        
        QPushButton:hover {
            background-color: #e0e0e0;
            border-color: #999;
        }
        
        QPushButton:pressed {
            background-color: #d0d0d0;
        }
        
        /* ==================== 表格样式 ==================== */
        QTableWidget {
            border: 1px solid #ccc;
            border-radius: 4px;
            background-color: #FFFFFF;
            gridline-color: #e0e0e0;
            font-size: 14px;
            selection-background-color: #e6f7ff;
            selection-color: #333;
        }
        
        QTableWidget::item {
            padding: 8px;
            color: #333;
        }
        
        QTableWidget::item:selected {
            background-color: #e6f7ff;
            color: #333;
        }
        
        QTableWidget::item:hover {
            background-color: #f5f5f5;
        }
        
        QTableWidget::item:alternate {
            background-color: #fafafa;
        }
        
        /* ==================== 表头样式 ==================== */
        QHeaderView::section {
            background-color: #f0f0f0;
            color: #333;
            font-size: 14px;
            font-weight: bold;
            padding: 8px;
            border: none;
            border-right: 1px solid #ccc;
            border-bottom: 1px solid #ccc;
        }
        
        QHeaderView::section:last {
            border-right: none;
        }
        
        /* ==================== 滚动条样式 ==================== */
        QScrollBar:vertical {
            border: none;
            background-color: #f0f0f0;
            width: 12px;
            border-radius: 6px;
            margin: 0;
        }
        
        QScrollBar::handle:vertical {
            background-color: #ccc;
            border-radius: 6px;
            min-height: 30px;
        }
        
        QScrollBar::handle:vertical:hover {
            background-color: #999;
        }
        
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            border: none;
            background: none;
            height: 0px;
        }
        
        QScrollBar:horizontal {
            border: none;
            background-color: #f0f0f0;
            height: 12px;
            border-radius: 6px;
            margin: 0;
        }
        
        QScrollBar::handle:horizontal {
            background-color: #ccc;
            border-radius: 6px;
            min-width: 30px;
        }
        
        QScrollBar::handle:horizontal:hover {
            background-color: #999;
        }
        
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
            border: none;
            background: none;
            width: 0px;
        }
    )");
}