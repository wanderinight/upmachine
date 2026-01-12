#include "SettingsPage.h"
#include "Views/Main/MainPage.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>
#include <QMessageBox>
#include <QInputDialog>
#include <QDir>


// SettingsPage 实现
SettingsPage::SettingsPage(QWidget* parent)
    : QWidget(parent)
    , m_mainLayout(nullptr)
    , m_scrollArea(nullptr)
    , m_scrollContent(nullptr)
    , m_runModeGroup(nullptr)
    , m_runModeCombo(nullptr)
    , m_runModeDescription(nullptr)
    , m_accountPermissionGroup(nullptr)
    , m_accountList(nullptr)
    , m_addAccountBtn(nullptr)
    , m_editAccountBtn(nullptr)
    , m_deleteAccountBtn(nullptr)
    , m_interfaceDisplayCombo(nullptr)
    , m_plcIpEdit(nullptr)
    , m_plcPortSpinBox(nullptr)
    , m_plcUnitIdSpinBox(nullptr)
    , m_plcConnectBtn(nullptr)
    , m_plcDisconnectBtn(nullptr)
    , m_plcConnectionStatusLabel(nullptr)
    , m_otherSettingsCombo(nullptr)
    , m_runModeBox(nullptr)
    , m_accountPermissionBox(nullptr)
    , m_interfaceDisplayBox(nullptr)
    , m_otherSettingsBox(nullptr)
    , m_mainPage(nullptr)
{
    setupUI();
    initStyle();
    initRunModeCombo();
    loadAccounts();
}

void SettingsPage::setupUI()
{
    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(20, 20, 20, 20);
    m_mainLayout->setSpacing(20);

    // 创建滚动区域
    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);

    m_scrollContent = new QWidget();
    QVBoxLayout* contentLayout = new QVBoxLayout(m_scrollContent);
    contentLayout->setSpacing(20);

    // 创建四个设置面板
    createRunModePanel();
    createAccountPermissionPanel();
    createInterfaceDisplayPanel();
    createOtherSettingsPanel();

    // 将折叠面板添加到布局中
    contentLayout->addWidget(m_runModeBox);
    contentLayout->addWidget(m_accountPermissionBox);
    contentLayout->addWidget(m_interfaceDisplayBox);
    contentLayout->addWidget(m_otherSettingsBox);
    contentLayout->addStretch();

    m_scrollArea->setWidget(m_scrollContent);
    m_mainLayout->addWidget(m_scrollArea);
}

void SettingsPage::createRunModePanel()
{
    QWidget* panel = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(panel);
    layout->setSpacing(15);

    m_runModeGroup = new QGroupBox("运行模式设置", panel);
    QVBoxLayout* runModeLayout = new QVBoxLayout(m_runModeGroup);
    runModeLayout->setSpacing(10);

    // 运行模式下拉框
    QHBoxLayout* comboLayout = new QHBoxLayout();
    comboLayout->addWidget(new QLabel("运行模式:"));
    m_runModeCombo = new QComboBox();
    comboLayout->addWidget(m_runModeCombo);
    comboLayout->addStretch();
    runModeLayout->addLayout(comboLayout);

    // 模式描述
    m_runModeDescription = new QLabel();
    m_runModeDescription->setWordWrap(true);
    m_runModeDescription->setStyleSheet("color: #666; font-size: 12px; padding: 10px; background-color: #f9f9f9; border-radius: 4px;");
    runModeLayout->addWidget(m_runModeDescription);

    layout->addWidget(m_runModeGroup);

    m_runModeBox = new CollapsibleBox("运行模式设置", this);
    m_runModeBox->setContentWidget(panel);

    connect(m_runModeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &SettingsPage::onRunModeChanged);
}

void SettingsPage::createAccountPermissionPanel()
{
    QWidget* panel = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(panel);
    layout->setSpacing(15);

    m_accountPermissionGroup = new QGroupBox("账号权限设置", panel);
    m_accountMainLayout = new QHBoxLayout(m_accountPermissionGroup);
    m_accountMainLayout->setSpacing(15);

    // 左侧账号列表
    m_accountListLayout = new QVBoxLayout();

    QHBoxLayout* searchLayout = new QHBoxLayout();
    searchLayout->addWidget(new QLabel("搜索账号:"));
    m_accountSearchEdit = new QLineEdit();
    m_accountSearchEdit->setPlaceholderText("输入账号名称进行搜索...");
    searchLayout->addWidget(m_accountSearchEdit);
    m_accountListLayout->addLayout(searchLayout);

    m_accountList = new QListWidget();
    m_accountList->setMaximumHeight(150);
    m_accountListLayout->addWidget(m_accountList);

    m_accountMainLayout->addLayout(m_accountListLayout, 2);

    // 右侧控制按钮
    m_accountControlLayout = new QVBoxLayout();
    m_accountControlLayout->setSpacing(10);

    m_addAccountBtn = new QPushButton("添加账号");
    m_editAccountBtn = new QPushButton("编辑账号");
    m_deleteAccountBtn = new QPushButton("删除账号");

    m_addAccountBtn->setStyleSheet("QPushButton { min-height: 30px; }");
    m_editAccountBtn->setStyleSheet("QPushButton { min-height: 30px; }");
    m_deleteAccountBtn->setStyleSheet("QPushButton { min-height: 30px; background-color: #ff4d4f; color: white; }");

    m_accountControlLayout->addWidget(m_addAccountBtn);
    m_accountControlLayout->addWidget(m_editAccountBtn);
    m_accountControlLayout->addWidget(m_deleteAccountBtn);
    m_accountControlLayout->addStretch();

    m_accountMainLayout->addLayout(m_accountControlLayout, 1);

    layout->addWidget(m_accountPermissionGroup);

    m_accountPermissionBox = new CollapsibleBox("账号权限设置", this);
    m_accountPermissionBox->setContentWidget(panel);

    // 连接信号槽
    connect(m_accountSearchEdit, &QLineEdit::textChanged, this, &SettingsPage::onSearchAccount);
    connect(m_addAccountBtn, &QPushButton::clicked, this, &SettingsPage::onAddAccount);
    connect(m_editAccountBtn, &QPushButton::clicked, this, &SettingsPage::onEditAccount);
    connect(m_deleteAccountBtn, &QPushButton::clicked, this, &SettingsPage::onDeleteAccount);
    connect(m_accountList, &QListWidget::itemClicked, this, &SettingsPage::onAccountSelected);
}

void SettingsPage::createInterfaceDisplayPanel()
{
    QWidget* panel = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(panel);
    layout->setSpacing(15);

    QGroupBox* group = new QGroupBox("界面显示设置", panel);
    QVBoxLayout* groupLayout = new QVBoxLayout(group);
    groupLayout->setSpacing(10);

    QHBoxLayout* comboLayout = new QHBoxLayout();
    comboLayout->addWidget(new QLabel("显示选项:"));
    m_interfaceDisplayCombo = new QComboBox();
    comboLayout->addWidget(m_interfaceDisplayCombo);
    comboLayout->addStretch();
    groupLayout->addLayout(comboLayout);

    // 添加提示标签
    QLabel* hintLabel = new QLabel("此功能暂时空置，敬请期待后续版本更新。");
    hintLabel->setStyleSheet("color: #999; font-style: italic; padding: 10px;");
    groupLayout->addWidget(hintLabel);

    layout->addWidget(group);

    m_interfaceDisplayBox = new CollapsibleBox("界面显示设置", this);
    m_interfaceDisplayBox->setContentWidget(panel);

    connect(m_interfaceDisplayCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &SettingsPage::onInterfaceDisplayChanged);
}

void SettingsPage::createOtherSettingsPanel()
{
    QWidget* panel = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(panel);
    layout->setSpacing(15);

    QGroupBox* group = new QGroupBox("PLC连接设置", panel);
    QVBoxLayout* groupLayout = new QVBoxLayout(group);
    groupLayout->setSpacing(12);

    // PLC IP地址
    QHBoxLayout* ipLayout = new QHBoxLayout();
    ipLayout->addWidget(new QLabel("PLC IP地址:"));
    m_plcIpEdit = new QLineEdit();
    m_plcIpEdit->setText("192.168.1.88");
    m_plcIpEdit->setMaximumWidth(200);
    ipLayout->addWidget(m_plcIpEdit);
    ipLayout->addStretch();
    groupLayout->addLayout(ipLayout);

    // PLC端口
    QHBoxLayout* portLayout = new QHBoxLayout();
    portLayout->addWidget(new QLabel("PLC端口:"));
    m_plcPortSpinBox = new QSpinBox();
    m_plcPortSpinBox->setMinimum(1);
    m_plcPortSpinBox->setMaximum(65535);
    m_plcPortSpinBox->setValue(502);
    m_plcPortSpinBox->setMaximumWidth(100);
    portLayout->addWidget(m_plcPortSpinBox);
    portLayout->addStretch();
    groupLayout->addLayout(portLayout);

    // PLC Unit ID
    QHBoxLayout* unitIdLayout = new QHBoxLayout();
    unitIdLayout->addWidget(new QLabel("PLC Unit ID:"));
    m_plcUnitIdSpinBox = new QSpinBox();
    m_plcUnitIdSpinBox->setMinimum(0);
    m_plcUnitIdSpinBox->setMaximum(255);
    m_plcUnitIdSpinBox->setValue(1);
    m_plcUnitIdSpinBox->setMaximumWidth(100);
    unitIdLayout->addWidget(m_plcUnitIdSpinBox);
    unitIdLayout->addStretch();
    groupLayout->addLayout(unitIdLayout);

    // 连接按钮
    QHBoxLayout* btnLayout = new QHBoxLayout();
    m_plcConnectBtn = new QPushButton("连接PLC");
    m_plcConnectBtn->setFixedSize(100, 35);
    m_plcConnectBtn->setStyleSheet(
        "QPushButton {"
        "  background-color: #0050B3;"
        "  color: white;"
        "  font-weight: bold;"
        "  border: none;"
        "  border-radius: 4px;"
        "}"
        "QPushButton:hover {"
        "  background-color: #0040A0;"
        "}"
        "QPushButton:pressed {"
        "  background-color: #003087;"
        "}"
    );

    m_plcDisconnectBtn = new QPushButton("断开连接");
    m_plcDisconnectBtn->setFixedSize(100, 35);
    m_plcDisconnectBtn->setStyleSheet(
        "QPushButton {"
        "  background-color: #8C8C8C;"
        "  color: white;"
        "  font-weight: bold;"
        "  border: none;"
        "  border-radius: 4px;"
        "}"
        "QPushButton:hover {"
        "  background-color: #7A7A7A;"
        "}"
        "QPushButton:pressed {"
        "  background-color: #686868;"
        "}"
        "QPushButton:disabled {"
        "  background-color: #BFBFBF;"
        "  color: #E0E0E0;"
        "}"
    );
    m_plcDisconnectBtn->setEnabled(false);

    btnLayout->addWidget(m_plcConnectBtn);
    btnLayout->addWidget(m_plcDisconnectBtn);
    btnLayout->addStretch();
    groupLayout->addLayout(btnLayout);

    // 连接状态标签
    QHBoxLayout* statusLayout = new QHBoxLayout();
    statusLayout->addWidget(new QLabel("连接状态:"));
    m_plcConnectionStatusLabel = new QLabel("未连接");
    m_plcConnectionStatusLabel->setStyleSheet(
        "color: #999; font-size: 13px; font-weight: bold; padding: 6px 12px; "
        "background-color: #F5F5F5; border-radius: 4px; border: 1px solid #E8E8E8;"
    );
    m_plcConnectionStatusLabel->setAlignment(Qt::AlignCenter);
    m_plcConnectionStatusLabel->setMinimumWidth(100);
    statusLayout->addWidget(m_plcConnectionStatusLabel);
    statusLayout->addStretch();
    groupLayout->addLayout(statusLayout);

    layout->addWidget(group);

    m_otherSettingsBox = new CollapsibleBox("其他设置", this);
    m_otherSettingsBox->setContentWidget(panel);

    // 连接信号槽
    connect(m_plcConnectBtn, &QPushButton::clicked, this, &SettingsPage::onPlcConnectClicked);
    connect(m_plcDisconnectBtn, &QPushButton::clicked, this, &SettingsPage::onPlcDisconnectClicked);
}

void SettingsPage::initStyle()
{
    setStyleSheet(R"(
        QWidget {
            font-family: "Microsoft YaHei", Arial, sans-serif;
            font-size: 14px;
            background-color: #F5F7FA;
        }

        QGroupBox {
            font-weight: bold;
            border: 1px solid #ccc;
            border-radius: 6px;
            margin-top: 10px;
            padding-top: 15px;
            background-color: white;
            Color: #3A96A8;
        }

        QGroupBox::title {
            subcontrol-origin: margin;
            left: 10px;
            padding: 0 5px 0 5px;
        }

        QComboBox {
            padding: 8px;
            border: 1px solid #ccc;
            border-radius: 4px;
            font-size: 14px;
            min-height: 20px;
            background-color: white;
        }

        QComboBox:focus {
            border: 2px solid #52C41A;
        }

        QComboBox::drop-down {
            border: none;
            width: 20px;
        }

        QComboBox::down-arrow {
            image: none;
            border-left: 5px solid transparent;
            border-right: 5px solid transparent;
            border-top: 5px solid #666;
            width: 0;
            height: 0;
        }

        QLineEdit {
            padding: 8px;
            border: 1px solid #ccc;
            border-radius: 4px;
            font-size: 14px;
            background-color: white;
        }

        QLineEdit:focus {
            border: 2px solid #52C41A;
        }

        QListWidget {
            border: 1px solid #ccc;
            border-radius: 4px;
            background-color: white;
            padding: 5px;
        }

        QListWidget::item {
            padding: 8px;
            border-bottom: 1px solid #eee;
        }

        QListWidget::item:selected {
            background-color: #e6f7ff;
            color: #1890ff;
        }

        QListWidget::item:hover {
            background-color: #f5f5f5;
        }

        QPushButton {
            background-color: #52C41A;
            color: white;
            border: none;
            border-radius: 4px;
            padding: 8px 16px;
            font-size: 14px;
            font-weight: bold;
        }

        QPushButton:hover {
            background-color: #73d13d;
        }

        QPushButton:pressed {
            background-color: #389e0d;
        }

        QPushButton:disabled {
            background-color: #f5f5f5;
            color: #ccc;
        }

        QLabel {
            color: #7DB8C4;
            font-size: 14px;
            background-color: transparent;
        }

        /* ==================== 折叠面板标题栏 ==================== */
        QToolButton#CollapseHeader {
            background-color: #3A96A8;
            border: 1px solid #ccc;
            border-radius: 6px;
            padding-left: 15px;
            font-size: 14px;
            font-weight: bold;
            color: #FFFFFF;
            text-align: left;
        }
        QToolButton#CollapseHeader:hover {
            background-color: #3A96A8;
        }
        QToolButton#CollapseHeader:checked {
            background-color: #3A96A8;
        }

        QScrollArea {
            border: none;
            background-color: #FFFFFF;
        }
    )");
}

void SettingsPage::initRunModeCombo()
{
    if (m_runModeCombo) {
        m_runModeCombo->addItems({ "自动模式", "手动模式", "调试模式" });
        // 默认选择自动模式（索引0）
        m_runModeCombo->setCurrentIndex(0);
        onRunModeChanged();
    }
}

void SettingsPage::onRunModeChanged()
{
    if (!m_runModeCombo || !m_runModeDescription) return;

    QString mode = m_runModeCombo->currentText();
    QString description;

    if (mode == "自动模式") {
        description = "自动模式：系统自动执行检测流程，适合大批量生产环境。";
    } else if (mode == "手动模式") {
        description = "手动模式：所有操作需要手动触发，适合精确控制和质量检验。";
    } else if (mode == "调试模式") {
        description = "调试模式：提供详细的调试信息和测试功能，适合系统开发和故障排查。";
    }

    m_runModeDescription->setText(description);

    // 发出信号通知主窗口模式已改变，发送完整模式名称
    emit operationModeChanged(mode);
}

void SettingsPage::onAccountPermissionChanged()
{
    // 账号权限变更处理
}

void SettingsPage::onInterfaceDisplayChanged()
{
    // 界面显示设置变更处理
}

void SettingsPage::onOtherSettingsChanged()
{
    // 其他设置变更处理
}

void SettingsPage::onSearchAccount(const QString& text)
{
    if (!m_accountList) return;

    // 简单的搜索实现
    for (int i = 0; i < m_accountList->count(); ++i) {
        QListWidgetItem* item = m_accountList->item(i);
        if (item) {
            bool visible = text.isEmpty() || item->text().contains(text, Qt::CaseInsensitive);
            item->setHidden(!visible);
        }
    }
}

void SettingsPage::onAddAccount()
{
    bool ok;
    QString accountName = QInputDialog::getText(this, "添加账号", "请输入账号名称:", QLineEdit::Normal, "", &ok);

    if (ok && !accountName.isEmpty()) {
        if (m_accountList) {
            QListWidgetItem* item = new QListWidgetItem(accountName);
            m_accountList->addItem(item);
            saveAccounts();
        }
    }
}

void SettingsPage::onEditAccount()
{
    if (!m_accountList) return;

    QListWidgetItem* current = m_accountList->currentItem();
    if (!current) {
        QMessageBox::information(this, "提示", "请先选择要编辑的账号。");
        return;
    }

    bool ok;
    QString newName = QInputDialog::getText(this, "编辑账号", "请输入新的账号名称:",
                                          QLineEdit::Normal, current->text(), &ok);

    if (ok && !newName.isEmpty()) {
        current->setText(newName);
        saveAccounts();
    }
}

void SettingsPage::onDeleteAccount()
{
    if (!m_accountList) return;

    QListWidgetItem* current = m_accountList->currentItem();
    if (!current) {
        QMessageBox::information(this, "提示", "请先选择要删除的账号。");
        return;
    }

    int ret = QMessageBox::question(this, "确认删除",
                                   QString("确定要删除账号 '%1' 吗？").arg(current->text()),
                                   QMessageBox::Yes | QMessageBox::No);

    if (ret == QMessageBox::Yes) {
        delete current;
        saveAccounts();
    }
}

void SettingsPage::onAccountSelected(QListWidgetItem* item)
{
    // 更新按钮状态
    bool hasSelection = item != nullptr;
    if (m_editAccountBtn) m_editAccountBtn->setEnabled(hasSelection);
    if (m_deleteAccountBtn) m_deleteAccountBtn->setEnabled(hasSelection);
}

void SettingsPage::loadAccounts()
{
    // 这里可以从配置文件或数据库加载账号
    // 暂时添加一些示例账号
    if (m_accountList) {
        m_accountList->addItem("管理员");
        m_accountList->addItem("操作员");
        m_accountList->addItem("观察员");

        // 默认禁用编辑和删除按钮
        if (m_editAccountBtn) m_editAccountBtn->setEnabled(false);
        if (m_deleteAccountBtn) m_deleteAccountBtn->setEnabled(false);
    }
}

void SettingsPage::saveAccounts()
{
    // 这里可以将账号保存到配置文件或数据库
    // 暂时只是占位实现
}

void SettingsPage::onPlcConnectClicked()
{
    if (!m_mainPage) {
        QMessageBox::warning(this, "连接失败", "主页面未初始化，请稍后重试");
        return;
    }

    QString ip = m_plcIpEdit->text();
    quint16 port = static_cast<quint16>(m_plcPortSpinBox->value());
    int unitId = m_plcUnitIdSpinBox->value();

    if (ip.isEmpty()) {
        QMessageBox::warning(this, "输入错误", "请输入PLC IP地址");
        return;
    }

    // 验证IP地址格式
    QStringList ipParts = ip.split(".");
    if (ipParts.size() != 4) {
        QMessageBox::warning(this, "输入错误", "IP地址格式不正确，请输入有效的IP地址（如：192.168.1.88）");
        return;
    }

    // 禁用输入框和连接按钮
    m_plcIpEdit->setEnabled(false);
    m_plcPortSpinBox->setEnabled(false);
    m_plcUnitIdSpinBox->setEnabled(false);
    m_plcConnectBtn->setEnabled(false);

    // 显示连接中状态
    m_plcConnectionStatusLabel->setText("连接中...");
    m_plcConnectionStatusLabel->setStyleSheet("font-size: 13px; font-weight: bold; padding: 6px 12px; color: #1890FF;");

    // 调用主页面的连接方法
    m_mainPage->connectToPlc(ip, port, unitId);
}

void SettingsPage::onPlcDisconnectClicked()
{
    if (!m_mainPage) {
        QMessageBox::warning(this, "断开失败", "主页面未初始化");
        return;
    }

    // 显示断开中状态
    m_plcConnectionStatusLabel->setText("断开中...");
    m_plcConnectionStatusLabel->setStyleSheet("font-size: 13px; font-weight: bold; padding: 6px 12px; color: #FF7A45;");
    
    // 禁用断开按钮
    m_plcDisconnectBtn->setEnabled(false);
    m_plcConnectBtn->setEnabled(false);

    // 调用主页面的断开方法
    m_mainPage->disconnectFromPlc();
}

void SettingsPage::onPlcConnectionStateChanged(bool connected)
{
    if (connected) {
        // 连接成功
        m_plcConnectionStatusLabel->setText("已连接");
        m_plcConnectionStatusLabel->setStyleSheet("font-size: 13px; font-weight: bold; padding: 6px 12px; color: #52C41A;");
        
        // 更新按钮状态
        m_plcConnectBtn->setEnabled(false);
        m_plcDisconnectBtn->setEnabled(true);
        
        // 禁用输入框
        m_plcIpEdit->setEnabled(false);
        m_plcPortSpinBox->setEnabled(false);
        m_plcUnitIdSpinBox->setEnabled(false);
    } else {
        // 连接断开
        m_plcConnectionStatusLabel->setText("未连接");
        m_plcConnectionStatusLabel->setStyleSheet(
            "color: #999; font-size: 13px; font-weight: bold; padding: 6px 12px; "
            "background-color: #F5F5F5; border-radius: 4px; border: 1px solid #E8E8E8;"
        );
        
        // 更新按钮状态
        m_plcConnectBtn->setEnabled(true);
        m_plcDisconnectBtn->setEnabled(false);
        
        // 启用输入框
        m_plcIpEdit->setEnabled(true);
        m_plcPortSpinBox->setEnabled(true);
        m_plcUnitIdSpinBox->setEnabled(true);
    }
}