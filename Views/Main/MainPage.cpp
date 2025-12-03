#include "MainPage.h"
#include "Views/Settings/SettingsPage.h"
#include "Views/Shell/PharmQCS.h"
#include <QDebug>
#include <QMessageBox>
#include <QFileDialog>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFile>
#include <QStandardPaths>
#include <QDir>
#include <QSettings>
#include <QShowEvent>
#include <QCoreApplication>
#include <QFileInfo>

MainPage::MainPage(QWidget *parent)
    : QWidget(parent)
    , m_modbusClient(nullptr)
    , m_currentReadIndex(0)
    , m_lastConnectionState(false)
    , m_isAutoConnecting(false)
    , m_hasAskedToLoadRecipe(false)
    , m_settingsPage(nullptr)
{
    // 创建Modbus客户端
    m_modbusClient = new ModbusTcpClient(this);
    
    // 连接Modbus信号
    connect(m_modbusClient, &ModbusTcpClient::connectionStateChanged,
            this, &MainPage::onModbusConnectionStateChanged);
    connect(m_modbusClient, &ModbusTcpClient::errorOccurred,
            this, &MainPage::onModbusError);
    // 线圈读取完成信号（用于轮询M202）
    connect(m_modbusClient, &ModbusTcpClient::coilReadCompleted,
            this, &MainPage::onCoilReadCompleted);
    
    // 连接数据读取完成信号
    connect(m_modbusClient, &ModbusTcpClient::holdingRegisterRealReadCompleted,
            this, &MainPage::onHoldingRegisterRealReadCompleted);
    
    setupUI();
    initStyle();
    
    // Timer for PLC data reading (每500ms读取一次)
    m_dataReadTimer = new QTimer(this);
    connect(m_dataReadTimer, &QTimer::timeout, this, &MainPage::onReadPlcData);

    // 脉冲信号轮询定时器（100ms）
    m_pulsePollTimer = new QTimer(this);
    m_pulsePollTimer->setInterval(100);
    connect(m_pulsePollTimer, &QTimer::timeout, this, &MainPage::onPulsePollTimeout);
    
    // 启动确认(M111)轮询定时器（100ms）
    m_startConfirmPollTimer = new QTimer(this);
    m_startConfirmPollTimer->setInterval(100);
    connect(m_startConfirmPollTimer, &QTimer::timeout, this, [this]() {
        if (!m_modbusClient || !m_modbusClient->isConnected()) {
            m_startConfirmPollTimer->stop();
            if (m_loadingDialog) m_loadingDialog->reject();
            return;
        }
        // 轮询读取 M111
        if (!m_modbusClient->readCoil(ModbusAddress::MZone::AutoRunStart)) {
            qDebug() << "[START-POLL] Read M" << ModbusAddress::MZone::AutoRunStart << "request failed";
        }
    });
    
    // 停止确认(M112)轮询定时器（100ms）
    m_stopConfirmPollTimer = new QTimer(this);
    m_stopConfirmPollTimer->setInterval(100);
    connect(m_stopConfirmPollTimer, &QTimer::timeout, this, [this]() {
        if (!m_modbusClient || !m_modbusClient->isConnected()) {
            m_stopConfirmPollTimer->stop();
            if (m_stopLoadingDialog) m_stopLoadingDialog->reject();
            return;
        }
        if (!m_modbusClient->readCoil(ModbusAddress::MZone::AutoRunStop)) {
            qDebug() << "[STOP-POLL] Read M" << ModbusAddress::MZone::AutoRunStop << "request failed";
        }
    });
    
    // 初始化连接状态
    updateConnectionStatus(false);

    // 初始化数据库
    m_dbManager = new DatabaseManager(this);
    m_dbManager->initDatabase();
    m_currentBatch = QDateTime::currentDateTime().toString("yyyyMMddHHmmss"); // 默认批次号，可替换
    m_waitingForRisingEdge = false;
    m_lastPulseValue = false;
}

MainPage::~MainPage() {}

void MainPage::setUserInfo(const UserInfo& userInfo)
{
    Q_UNUSED(userInfo);
    QTimer::singleShot(500, this, &MainPage::askToLoadLastRecipe);
}

bool MainPage::isModbusConnected() const
{
    if (m_modbusClient) return m_modbusClient->isConnected();
    return false;
}

void MainPage::setupUI()
{
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(30, 30, 30, 30);
    mainLayout->setSpacing(25);

    // --- Product & Recipe Section ---
    QGroupBox* productGroup = new QGroupBox("产品信息", this);
    QGridLayout* productLayout = new QGridLayout(productGroup);
    productLayout->setContentsMargins(15, 20, 15, 15);
    productLayout->setSpacing(15);
    
    // 产品名称
    QLabel* productNameLabel = new QLabel("产品名称:", this);
    productNameLabel->setStyleSheet("color: #333; font-weight: 600; font-size: 13px;");
    productLayout->addWidget(productNameLabel, 0, 0);
    m_productNameEdit = new QLineEdit(this);
    m_productNameEdit->setReadOnly(true);
    m_productNameEdit->setMinimumHeight(32);
    productLayout->addWidget(m_productNameEdit, 0, 1);

    // 当前配方
    QLabel* recipeLabel = new QLabel("当前配方:", this);
    recipeLabel->setStyleSheet("color: #333; font-weight: 600; font-size: 13px;");
    productLayout->addWidget(recipeLabel, 0, 2);
    m_recipeEdit = new QLineEdit(this);
    m_recipeEdit->setReadOnly(true);
    m_recipeEdit->setMinimumHeight(32);
    productLayout->addWidget(m_recipeEdit, 0, 3);
    
    // 打开配方按钮
    m_openRecipeBtn = new QPushButton("打开配方", this);
    m_openRecipeBtn->setFixedSize(100, 32);
    m_openRecipeBtn->setStyleSheet(
        "QPushButton {"
        "  background-color: #0050B3;"
        "  color: white;"
        "  font-size: 13px;"
        "  font-weight: bold;"
        "  border: none;"
        "  border-radius: 4px;"
        "  padding: 0px;"
        "}"
        "QPushButton:hover {"
        "  background-color: #0040A0;"
        "}"
        "QPushButton:pressed {"
        "  background-color: #003087;"
        "}"
    );
    productLayout->addWidget(m_openRecipeBtn, 0, 4);
    connect(m_openRecipeBtn, &QPushButton::clicked, this, &MainPage::onOpenRecipeClicked);

    // 是否留样
    QLabel* sampleLabel = new QLabel("是否留样:", this);
    sampleLabel->setStyleSheet("color: #333; font-weight: 600; font-size: 13px;");
    productLayout->addWidget(sampleLabel, 1, 2);
    m_sampleRetentionEdit = new QLineEdit(this);
    m_sampleRetentionEdit->setReadOnly(true);
    m_sampleRetentionEdit->setMinimumHeight(32);
    productLayout->addWidget(m_sampleRetentionEdit, 1, 3);

    mainLayout->addWidget(productGroup);

    // --- Real-time Data Section ---
    QGroupBox* dataGroup = new QGroupBox("实时测量数据", this);
    QGridLayout* dataLayout = new QGridLayout(dataGroup);
    dataLayout->setContentsMargins(15, 20, 15, 15);
    dataLayout->setSpacing(15);

    // Helper to create big value labels with modern design
    auto createValueLabel = [this](const QString& title, QLabel*& labelPtr) {
        QFrame* frame = new QFrame(this);
        frame->setFrameStyle(QFrame::NoFrame);
        frame->setStyleSheet(
            "QFrame {"
            "  background-color: #FAFAFA;"
            "  border: 1px solid #E8E8E8;"
            "  border-radius: 6px;"
            "}"
        );
        frame->setMinimumHeight(100);
        
        QVBoxLayout* v = new QVBoxLayout(frame);
        v->setContentsMargins(12, 12, 12, 12);
        v->setSpacing(8);
        
        QLabel* titleLbl = new QLabel(title, frame);
        titleLbl->setAlignment(Qt::AlignCenter);
        titleLbl->setStyleSheet("color: #666; font-size: 12px; font-weight: 500;");
        
        labelPtr = new QLabel("0.00", frame);
        labelPtr->setAlignment(Qt::AlignCenter);
        labelPtr->setStyleSheet("color: #0050B3; font-size: 28px; font-weight: bold;");
        
        v->addWidget(titleLbl);
        v->addWidget(labelPtr);
        v->addStretch();
        return frame;
    };

    dataLayout->addWidget(createValueLabel("重量 (mg)", m_weightLabel), 0, 0);
    dataLayout->addWidget(createValueLabel("厚度 (mm)", m_thicknessLabel), 0, 1);
    dataLayout->addWidget(createValueLabel("直径 (mm)", m_diameterLabel), 0, 2);
    dataLayout->addWidget(createValueLabel("硬度 (N)", m_hardnessLabel), 0, 3);

    mainLayout->addWidget(dataGroup);

    // --- Machine State Section ---
    QGroupBox* stateGroup = new QGroupBox("设备状态", this);
    QHBoxLayout* stateLayout = new QHBoxLayout(stateGroup);
    stateLayout->setContentsMargins(15, 20, 15, 15);
    stateLayout->setSpacing(40);

    // 备料杯
    QLabel* materialLabel = new QLabel("备料杯:", this);
    materialLabel->setStyleSheet("color: #333; font-weight: 600; font-size: 13px;");
    stateLayout->addWidget(materialLabel);
    m_materialCupLabel = new QLabel("未启用", this);
    m_materialCupLabel->setStyleSheet("color: #0050B3; font-weight: bold; font-size: 16px;");
    stateLayout->addWidget(m_materialCupLabel);
    
    stateLayout->addSpacing(20);
    
    // 留样杯
    QLabel* sampleCupLabel = new QLabel("留样杯:", this);
    sampleCupLabel->setStyleSheet("color: #333; font-weight: 600; font-size: 13px;");
    stateLayout->addWidget(sampleCupLabel);
    m_sampleCupLabel = new QLabel("未启用", this);
    m_sampleCupLabel->setStyleSheet("color: #0050B3; font-weight: bold; font-size: 16px;");
    stateLayout->addWidget(m_sampleCupLabel);
    
    stateLayout->addStretch();

    mainLayout->addWidget(stateGroup);

    // --- Modbus连接控制区域 ---
    // PLC连接已移至设置页面，这里只创建UI组件用于内部状态管理
    m_connectBtn = new QPushButton("连接PLC", this);
    m_connectBtn->setFixedSize(120, 40);
    m_connectBtn->setVisible(false);  // 隐藏按钮
    
    m_disconnectBtn = new QPushButton("断开连接", this);
    m_disconnectBtn->setFixedSize(120, 40);
    m_disconnectBtn->setVisible(false);  // 隐藏按钮
    m_disconnectBtn->setEnabled(false);
    
    m_connectionStatusLabel = new QLabel("未连接", this);
    m_connectionStatusLabel->setVisible(false);  // 隐藏标签
    
    // --- Control Buttons ---
    QHBoxLayout* btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(20);
    
    m_startBtn = new QPushButton("启动", this);
    m_startBtn->setFixedSize(160, 60);
    m_startBtn->setStyleSheet(
        "QPushButton {"
        "  background-color: #52C41A;"
        "  color: white;"
        "  font-size: 18px;"
        "  font-weight: bold;"
        "  border: none;"
        "  border-radius: 6px;"
        "}"
        "QPushButton:hover {"
        "  background-color: #45A517;"
        "}"
        "QPushButton:pressed {"
        "  background-color: #389E0D;"
        "}"
    );
    
    m_stopBtn = new QPushButton("停止", this);
    m_stopBtn->setFixedSize(160, 60);
    m_stopBtn->setStyleSheet(
        "QPushButton {"
        "  background-color: #FF4D4F;"
        "  color: white;"
        "  font-size: 18px;"
        "  font-weight: bold;"
        "  border: none;"
        "  border-radius: 6px;"
        "}"
        "QPushButton:hover {"
        "  background-color: #FF7875;"
        "}"
        "QPushButton:pressed {"
        "  background-color: #D9363E;"
        "}"
    );

    btnLayout->addStretch();
    btnLayout->addWidget(m_startBtn);
    btnLayout->addWidget(m_stopBtn);
    btnLayout->addStretch();

    mainLayout->addLayout(btnLayout);
    
    // Connect buttons
    connect(m_startBtn, &QPushButton::clicked, this, &MainPage::onStartClicked);
    connect(m_stopBtn, &QPushButton::clicked, this, &MainPage::onStopClicked);
    connect(m_connectBtn, &QPushButton::clicked, this, &MainPage::onConnectClicked);
    connect(m_disconnectBtn, &QPushButton::clicked, this, &MainPage::onDisconnectClicked);
}

void MainPage::onOpenRecipeClicked()
{
    // 显示配方列表对话框
    RecipeListDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted) {
        QString filePath = dialog.getSelectedRecipePath();
        if (!filePath.isEmpty()) {
            // 加载配方文件
            if (loadRecipeFromFile(filePath)) {
                // 保存本次选择的配方路径
                saveLastRecipePath(filePath);
                QMessageBox::information(this, "打开成功", 
                    QString("配方已成功加载！\n\n文件路径：%1").arg(filePath));
            }
        }
    }
}

bool MainPage::loadRecipeFromFile(const QString& filePath)
{
    // 读取文件
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "打开失败", 
            QString("无法读取文件：\n%1\n%2").arg(filePath, file.errorString()));
        return false;
    }
    
    QByteArray fileData = file.readAll();
    file.close();
    
    // 判断文件是否加密（检查文件开头）
    bool encrypted = fileData.startsWith("ENCRYPTED:");
    
    // 如果需要解密（使用与RecipePage相同的解密方法）
    if (encrypted) {
        // 跳过 "ENCRYPTED:" 头
        QByteArray data = fileData.mid(10);
        data = QByteArray::fromBase64(data);
        
        // 简单的XOR解密（与RecipePage保持一致）
        QString decryptionKey = "PharmQCS_DefaultKey_2024";
        QByteArray keyBytes = decryptionKey.toUtf8();
        QByteArray decrypted = data;
        
        for (int i = 0; i < decrypted.size(); ++i) {
            decrypted[i] = decrypted[i] ^ keyBytes[i % keyBytes.size()];
        }
        
        fileData = decrypted;
    }
    
    // 解析JSON
    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(fileData, &error);
    
    if (error.error != QJsonParseError::NoError) {
        QMessageBox::critical(this, "加载失败", 
            QString("JSON解析错误：\n%1").arg(error.errorString()));
        return false;
    }
    
    QJsonObject root = doc.object();
    
    // 读取产品名称
    QString productName = "";
    if (root.contains("productName") && root["productName"].isString()) {
        productName = root["productName"].toString();
        m_productNameEdit->setText(productName);
    } else {
        m_productNameEdit->setText("");
    }
    
    // 读取配方名称
    QString recipeName = "";
    if (root.contains("recipeName") && root["recipeName"].isString()) {
        recipeName = root["recipeName"].toString();
        m_recipeEdit->setText(recipeName);
    } else {
        m_recipeEdit->setText("");
    }
    
    // 读取是否留样和备料信息
    bool enableSample = false;
    bool enableSpare = false;
    int sampleCupNo = 0;
    int spareCupNo = 0;
    
    if (root.contains("basic") && root["basic"].isObject()) {
        QJsonObject basic = root["basic"].toObject();
        if (basic.contains("enableSample") && basic["enableSample"].isBool()) {
            enableSample = basic["enableSample"].toBool();
        }
        if (basic.contains("enableSpare") && basic["enableSpare"].isBool()) {
            enableSpare = basic["enableSpare"].toBool();
        }
        if (basic.contains("sampleCupNo") && basic["sampleCupNo"].isDouble()) {
            sampleCupNo = basic["sampleCupNo"].toInt();
        }
        if (basic.contains("spareCupNo") && basic["spareCupNo"].isDouble()) {
            spareCupNo = basic["spareCupNo"].toInt();
        }
    }
    
    // 显示是否留样（"是"或"否"）
    m_sampleRetentionEdit->setText(enableSample ? "是" : "否");
    
    // 更新备料杯和留样杯显示
    if (enableSpare) {
        m_materialCupLabel->setText(QString::number(spareCupNo));
    } else {
        m_materialCupLabel->setText("未启用");
    }
    
    if (enableSample) {
        m_sampleCupLabel->setText(QString::number(sampleCupNo));
    } else {
        m_sampleCupLabel->setText("未启用");
    }
    
    qDebug() << "配方加载成功 - 产品名称:" << productName
             << "配方名称:" << recipeName 
             << "是否留样:" << (enableSample ? "是" : "否")
             << "留样杯号:" << (enableSample ? QString::number(sampleCupNo) : "未启用")
             << "是否备料:" << (enableSpare ? "是" : "否")
             << "备料杯号:" << (enableSpare ? QString::number(spareCupNo) : "未启用");
    
    // 通知配方页面也加载该配方
    // MainPage是PharmQCS的子窗口，通过parent()获取主窗口
    QWidget* mainWindow = this;
    while (mainWindow && mainWindow->parent()) {
        QWidget* parent = qobject_cast<QWidget*>(mainWindow->parent());
        if (!parent) break;
        mainWindow = parent;
    }
    
    // 尝试转换为PharmQCS
    PharmQCS* pharmQCS = qobject_cast<PharmQCS*>(mainWindow);
    if (pharmQCS) {
        pharmQCS->loadRecipeInRecipePage(filePath);
    }
    
    return true;
}

void MainPage::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
}

void MainPage::saveLastRecipePath(const QString& filePath)
{
    // 使用IniFormat确保跨平台持久化（Windows/Linux/Mac都使用配置文件）
    QSettings settings(QSettings::IniFormat, QSettings::UserScope, 
                       QCoreApplication::organizationName(), 
                       QCoreApplication::applicationName());
    settings.setValue("MainPage/LastRecipePath", filePath);
    settings.sync();  // 立即同步到磁盘，确保断电后也能保存
}

QString MainPage::getLastRecipePath()
{
    // 使用IniFormat确保跨平台持久化
    QSettings settings(QSettings::IniFormat, QSettings::UserScope, 
                       QCoreApplication::organizationName(), 
                       QCoreApplication::applicationName());
    return settings.value("MainPage/LastRecipePath", "").toString();
}

void MainPage::askToLoadLastRecipe()
{
    // 只询问一次（避免重复询问）
    if (m_hasAskedToLoadRecipe) {
        return;
    }
    m_hasAskedToLoadRecipe = true;
    
    QString lastRecipePath = getLastRecipePath();
    if (lastRecipePath.isEmpty() || !QFile::exists(lastRecipePath)) {
        // 如果没有上次的配方或文件不存在，直接返回
        qDebug() << "没有上次打开的配方或文件不存在";
        return;
    }
    
    // 获取配方文件名用于显示
    QFileInfo fileInfo(lastRecipePath);
    QString recipeFileName = fileInfo.fileName();
    
    // 询问用户是否要打开上次的配方（断电重启后也能恢复）
    QMessageBox::StandardButton reply = QMessageBox::question(
        this,
        "打开配方",
        QString("是否打开上次打开的配方？\n\n配方文件：%1").arg(recipeFileName),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::Yes
    );
    
    if (reply == QMessageBox::Yes) {
        // 用户选择"是"，延迟加载，确保UI完全初始化
        QTimer::singleShot(100, this, [this, lastRecipePath]() {
            if (loadRecipeFromFile(lastRecipePath)) {
                qDebug() << "用户确认加载上次选择的配方:" << lastRecipePath;
            } else {
                qDebug() << "加载配方失败，文件可能已删除或损坏:" << lastRecipePath;
                QMessageBox::warning(this, "加载失败", 
                    QString("无法加载配方文件：\n%1\n\n文件可能已删除或损坏。").arg(lastRecipePath));
                // 如果文件不存在或加载失败，清除保存的路径
                saveLastRecipePath("");
            }
        });
    } else {
        // 用户选择"否"，不加载配方
        qDebug() << "用户选择不加载上次的配方";
    }
}

void MainPage::initStyle()
{
    // Modern enterprise-style design
    setStyleSheet(R"(
        QWidget {
            background-color: #FFFFFF;
        }
        QGroupBox {
            font-weight: 600;
            border: 1px solid #E8E8E8;
            border-radius: 6px;
            margin-top: 12px;
            padding-top: 18px;
            padding-left: 12px;
            padding-right: 12px;
            padding-bottom: 12px;
            color: #333333;
            font-size: 14px;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top left;
            padding: 0 8px;
            left: 10px;
            color: #333333;
            font-weight: 600;
            font-size: 14px;
        }
        QLabel {
            color: #333333;
            font-size: 13px;
        }
        QLineEdit {
            padding: 8px 10px;
            border: 1px solid #D9D9D9;
            border-radius: 4px;
            background-color: #FAFAFA;
            color: #333333;
            font-size: 13px;
            selection-background-color: #0050B3;
        }
        QLineEdit:focus {
            border: 1px solid #0050B3;
            background-color: #FFFFFF;
        }
        QLineEdit:read-only {
            background-color: #F5F5F5;
            color: #666666;
        }
    )");
}

void MainPage::onStartClicked()
{
    qDebug() << "====================[START BUTTON CLICKED]====================";
    qDebug() << "[START] Timestamp:" << QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss.zzz");
    if (!m_modbusClient || !m_modbusClient->isConnected()) {
        qDebug() << "[START][ERROR] PLC not connected. Abort start.";
        QMessageBox::warning(this, "未连接", "PLC未连接，无法启动");
        return;
    }
    qDebug() << "[START] PLC connection state string:" << m_modbusClient->getConnectionStateString();
    qDebug() << "[START] Current batch:" << m_currentBatch;
    qDebug() << "[START] Current final data (Weight/Thickness/Diameter/Hardness):" 
             << m_weightLabel->text() << m_thicknessLabel->text() 
             << m_diameterLabel->text() << m_hardnessLabel->text();
    qDebug() << "[START] Writing AutoRunStart (M" << ModbusAddress::MZone::AutoRunStart << ") value=ON";
    if (!m_modbusClient->writeCoil(ModbusAddress::MZone::AutoRunStart, ModbusAddress::CoilOn)) {
        qDebug() << "[START][ERROR] Write coil M" << ModbusAddress::MZone::AutoRunStart << " failed";
        QMessageBox::warning(this, "写入失败", "启动信号写入失败");
        return;
    }
    qDebug() << "[START] Write success.";
    // 重新开始等待脉冲上升沿
    m_waitingForRisingEdge = true;
    m_lastPulseValue = false; // 强制认为之前为0
    qDebug() << "[START] WaitingForRisingEdge set true, lastPulseValue reset to false.";
    if (!m_pulsePollTimer->isActive()) {
        m_pulsePollTimer->start();
        qDebug() << "[START] Pulse polling timer started. Interval(ms):" << m_pulsePollTimer->interval();
    } else {
        qDebug() << "[START] Pulse polling timer already active. Interval(ms):" << m_pulsePollTimer->interval();
    }
    // 显示不可手动关闭的加载中提示
    if (!m_loadingDialog) {
        m_loadingDialog = new QDialog(this, Qt::Dialog | Qt::CustomizeWindowHint | Qt::WindowTitleHint);
        m_loadingDialog->setWindowTitle("加载中...");
        m_loadingDialog->setModal(true);
        m_loadingDialog->setWindowFlag(Qt::WindowCloseButtonHint, false);
        QVBoxLayout* v = new QVBoxLayout(m_loadingDialog);
        QLabel* lbl = new QLabel("系统正在启动，请稍候...", m_loadingDialog);
        lbl->setAlignment(Qt::AlignCenter);
        v->addWidget(lbl);
        m_loadingDialog->resize(300, 120);
    }
    m_loadingDialog->show();
    // 开始轮询M111
    m_startConfirmPollTimer->start();
    qDebug() << "==============================================================";
}

void MainPage::onStopClicked()
{
    qDebug() << "Stop button clicked";
    // 停止对 M202 轮询
    if (m_pulsePollTimer && m_pulsePollTimer->isActive()) {
        m_pulsePollTimer->stop();
        qDebug() << "[STOP] Pulse polling timer stopped.";
    }
    if (!m_modbusClient || !m_modbusClient->isConnected()) {
        qWarning() << "[STOP] PLC not connected";
        return;
    }
    // 写 M112 = 1
    bool ok = m_modbusClient->writeCoil(ModbusAddress::MZone::AutoRunStop, ModbusAddress::CoilOn);
    qDebug() << "[STOP] Write M" << ModbusAddress::MZone::AutoRunStop << "= ON result:" << ok;
    if (!ok) return;
    // 显示不可关闭的停止加载对话框
    if (!m_stopLoadingDialog) {
        m_stopLoadingDialog = new QDialog(this, Qt::Dialog | Qt::CustomizeWindowHint | Qt::WindowTitleHint);
        m_stopLoadingDialog->setWindowTitle("停止中...");
        m_stopLoadingDialog->setModal(true);
        m_stopLoadingDialog->setWindowFlag(Qt::WindowCloseButtonHint, false);
        QVBoxLayout* v = new QVBoxLayout(m_stopLoadingDialog);
        QLabel* lbl = new QLabel("系统正在停止，请稍候...", m_stopLoadingDialog);
        lbl->setAlignment(Qt::AlignCenter);
        v->addWidget(lbl);
        m_stopLoadingDialog->resize(300, 120);
    }
    m_stopLoadingDialog->show();
    // 开始轮询 M112
    m_stopConfirmPollTimer->start();
}

void MainPage::onConnectClicked()
{
    if (!m_modbusClient) {
        QMessageBox::warning(this, "连接失败", "Modbus客户端未初始化");
        return;
    }
    
    // 显示连接中状态
    m_connectBtn->setEnabled(false);
    m_connectionStatusLabel->setText("连接中...");
    m_connectionStatusLabel->setStyleSheet("font-size: 14px; font-weight: bold; padding: 5px 15px; color: #1890FF;");
    
    // 发起连接
    bool success = m_modbusClient->connectToPlc(PLC_IP, PLC_PORT, PLC_UNIT_ID);
    
    if (!success) {
        // 连接请求失败，恢复按钮状态
        m_connectBtn->setEnabled(true);
        m_connectionStatusLabel->setText("连接失败");
        m_connectionStatusLabel->setStyleSheet("font-size: 14px; font-weight: bold; padding: 5px 15px; color: #FF4D4F;");
    }
    // 如果成功，等待连接状态变化信号来更新UI
}

void MainPage::onDisconnectClicked()
{
    if (m_modbusClient) {
        m_modbusClient->disconnectFromPlc();
    }
}

void MainPage::onModbusConnectionStateChanged(bool connected)
{
    if (!m_modbusClient) {
        return;
    }
    
    QString stateStr = m_modbusClient->getConnectionStateString();
    qDebug() << "连接状态变化 - connected:" << connected << "状态字符串:" << stateStr 
             << "上次状态:" << m_lastConnectionState;
    
    // 只在状态真正改变时显示提示（避免重复提示）
    if (connected && !m_lastConnectionState && stateStr == "已连接") {
        // 从未连接变为已连接
        m_lastConnectionState = true;
        updateConnectionStatus(true);
        
        // 发送信号给SettingsPage
        emit plcConnectionStateChanged(true);
        
        // 只在手动连接时显示成功提示，自动连接时不显示
        if (!m_isAutoConnecting) {
            QMessageBox::information(this, "连接成功", 
                QString("已成功连接到PLC\nIP地址: %1\n端口: %2\n设备地址: %3")
                    .arg(PLC_IP).arg(PLC_PORT).arg(PLC_UNIT_ID));
        }
        
        // 重置自动连接标志
        m_isAutoConnecting = false;
        
        // 连接成功后立即读取一次数据，然后启动定时器
        m_readQueue.clear();  // 清空队列
        m_currentReadIndex = 0;  // 重置索引
        onReadPlcData();
        m_dataReadTimer->start(2000);  // 每2秒读取一次（因为串行读取需要时间）
    } else if (!connected && m_lastConnectionState && stateStr == "未连接") {
        // 从已连接变为未连接
        m_lastConnectionState = false;
        m_dataReadTimer->stop();
        updateConnectionStatus(false);
        
        // 发送信号给SettingsPage
        emit plcConnectionStateChanged(false);
        
        // 重置自动连接标志
        m_isAutoConnecting = false;
        
        // 不显示断开提示，因为可能是用户主动断开
    } else {
        // 状态没有真正改变，或处于中间状态，只更新UI
        updateConnectionStatus(connected);
        // 更新状态标志（但不显示提示）
        if (stateStr == "已连接") {
            m_lastConnectionState = true;
            emit plcConnectionStateChanged(true);
        } else if (stateStr == "未连接") {
            m_lastConnectionState = false;
            emit plcConnectionStateChanged(false);
        }
    }
}

void MainPage::onModbusError(const QString& errorMessage)
{
    qDebug() << "Modbus错误:" << errorMessage;
    
    // 只有在未连接状态时才显示错误提示
    // 这样可以避免在连接过程中误报错误
    if (m_modbusClient && !m_modbusClient->isConnected()) {
        // 检查是否正在连接中，如果是则不显示错误（避免误报）
        QString stateStr = m_modbusClient->getConnectionStateString();
        if (stateStr != "连接中...") {
            QMessageBox::critical(this, "连接失败", 
                QString("无法连接到PLC\n\n错误信息: %1\n\n请检查:\n1. PLC是否已启动\n2. IP地址是否正确: %2\n3. 网络连接是否正常")
                    .arg(errorMessage).arg(PLC_IP));
            
            // 恢复连接按钮状态
            m_connectBtn->setEnabled(true);
            m_disconnectBtn->setEnabled(false);
            updateConnectionStatus(false);
        }
    }
}

void MainPage::updateConnectionStatus(bool connected)
{
    if (connected) {
        m_connectionStatusLabel->setText("已连接");
        m_connectionStatusLabel->setStyleSheet("font-size: 14px; font-weight: bold; padding: 5px 15px; color: #52C41A;");
        m_connectBtn->setEnabled(false);
        m_disconnectBtn->setEnabled(true);
    } else {
        m_connectionStatusLabel->setText("未连接");
        m_connectionStatusLabel->setStyleSheet("font-size: 14px; font-weight: bold; padding: 5px 15px; color: #999;");
        m_connectBtn->setEnabled(true);
        m_disconnectBtn->setEnabled(false);
    }
}

void MainPage::onReadPlcData()
{
    if (!m_modbusClient || !m_modbusClient->isConnected()) {
        qDebug() << "无法读取PLC数据：客户端未连接";
        return;
    }
    
    // 初始化读取队列 - 读取最终数据（按地址顺序）
    if (m_readQueue.isEmpty()) {
        m_readQueue.clear();
        m_readQueue.append({ModbusAddress::DZone::FinalDataWeight, "重量"});      // D1102
        m_readQueue.append({ModbusAddress::DZone::FinalDataThickness, "厚度"});    // D1104
        m_readQueue.append({ModbusAddress::DZone::FinalDataDiameter, "直径"});     // D1106
        m_readQueue.append({ModbusAddress::DZone::FinalDataHardness, "硬度"});     // D1108
        m_currentReadIndex = 0;
    }
    
    // 如果队列为空，重新初始化
    if (m_currentReadIndex >= m_readQueue.size()) {
        m_currentReadIndex = 0;
    }
    
    // 串行读取：一次只读取一个
    readNextData();
}

void MainPage::readNextData()
{
    if (m_currentReadIndex >= m_readQueue.size()) {
        return;
    }
    
    ReadRequest req = m_readQueue[m_currentReadIndex];
    qDebug() << "读取" << req.name << "地址:" << req.address;
    
    bool ret = m_modbusClient->readHoldingRegisterReal(req.address);
    if (!ret) {
        qDebug() << "读取" << req.name << "请求发送失败";
        // 继续读取下一个
        m_currentReadIndex++;
        if (m_currentReadIndex < m_readQueue.size()) {
            QTimer::singleShot(100, this, &MainPage::readNextData);
        }
    }
}

void MainPage::onHoldingRegisterRealReadCompleted(quint16 address, float value)
{
    using namespace ModbusAddress::DZone;
    
    qDebug() << "收到数据读取完成信号 - 地址:" << address << "值:" << value;
    
    // 根据地址更新对应的UI显示 - 使用最终数据
    if (address == FinalDataWeight) {
        // 重量 (mg)
        QString weightText = QString::number(value, 'f', 2);
        m_weightLabel->setText(weightText);
        qDebug() << "更新重量显示:" << weightText;
    }
    else if (address == FinalDataThickness) {
        // 厚度 (mm)
        QString thicknessText = QString::number(value, 'f', 2);
        m_thicknessLabel->setText(thicknessText);
        qDebug() << "更新厚度显示:" << thicknessText;
    }
    else if (address == FinalDataDiameter) {
        // 直径 (mm)
        QString diameterText = QString::number(value, 'f', 2);
        m_diameterLabel->setText(diameterText);
        qDebug() << "更新直径显示:" << diameterText;
    }
    else if (address == FinalDataHardness) {
        // 硬度 (N)
        QString hardnessText = QString::number(value, 'f', 2);
        m_hardnessLabel->setText(hardnessText);
        qDebug() << "更新硬度显示:" << hardnessText;
    }
    else {
        qDebug() << "未处理的地址:" << address;
    }
    
    // 读取下一个数据（延迟100ms，避免请求过快）
    m_currentReadIndex++;
    if (m_currentReadIndex < m_readQueue.size()) {
        QTimer::singleShot(100, this, &MainPage::readNextData);
    } else {
        // 所有数据读取完成，清空队列，等待下次定时器触发
        m_readQueue.clear();
        m_currentReadIndex = 0;
    }
}

void MainPage::connectToPlc(const QString& ip, quint16 port, int unitId)
{
    if (!m_modbusClient) {
        QMessageBox::warning(this, "连接失败", "Modbus客户端未初始化");
        // 通知SettingsPage连接失败
        if (m_settingsPage) {
            emit plcConnectionStateChanged(false);
        }
        return;
    }
    
    // 检查是否是自动连接（来自登录后的自动连接）
    // 如果IP是默认值且当前未连接，则认为是自动连接
    m_isAutoConnecting = (ip == "192.168.1.88" && port == 502 && unitId == 1 && !m_modbusClient->isConnected());
    
    // 发起连接
    bool success = m_modbusClient->connectToPlc(ip, port, unitId);
    
    if (!success) {
        // 连接请求失败
        bool wasAutoConnecting = m_isAutoConnecting;  // 保存标志值
        m_isAutoConnecting = false;  // 重置标志
        
        // 显示错误提示（无论是自动连接还是手动连接）
        QMessageBox::critical(this, "连接失败", 
            QString("无法连接到PLC\n\nIP地址: %1\n端口: %2\n设备地址: %3\n\n请检查：\n1. PLC是否已启动\n2. IP地址是否正确\n3. 网络连接是否正常")
                .arg(ip).arg(port).arg(unitId));
        
        // 通知SettingsPage连接失败
        if (m_settingsPage) {
            emit plcConnectionStateChanged(false);
        }
    }
}

void MainPage::disconnectFromPlc()
{
    if (m_modbusClient) {
        m_modbusClient->disconnectFromPlc();
    }
}

void MainPage::setSettingsPage(SettingsPage* settingsPage)
{
    m_settingsPage = settingsPage;
    
    // 连接PLC连接状态变化信号
    if (m_settingsPage) {
        connect(this, &MainPage::plcConnectionStateChanged,
                m_settingsPage, &SettingsPage::onPlcConnectionStateChanged);
    }
}

void MainPage::onCoilReadCompleted(quint16 address, bool value)
{
    if (address == ModbusAddress::MZone::LowerComputerPulseSignal) {
        qDebug() << "[PULSE] Read M" << address << "value=" << value
                 << " lastPulse=" << m_lastPulseValue
                 << " waitingForRising=" << m_waitingForRisingEdge;
        // 上升沿检测
        if (m_waitingForRisingEdge && !m_lastPulseValue && value) {
            qDebug() << "[PULSE] Rising edge detected (0->1). Capturing data to DB.";
            double weight = m_weightLabel->text().toDouble();
            double thickness = m_thicknessLabel->text().toDouble();
            double diameter = m_diameterLabel->text().toDouble();
            double hardness = m_hardnessLabel->text().toDouble();
            qDebug() << "[PULSE] Data snapshot (batch, w, t, d, h):" << m_currentBatch << weight << thickness << diameter << hardness;
            bool inserted = (m_dbManager && m_dbManager->insertTabletInspectionRecord(m_currentBatch, weight, thickness, diameter, hardness));
            if (inserted) {
                qDebug() << "[PULSE] Insert tablet_inspection_records SUCCESS.";
                // 存储完毕后，将M201置1，150ms后置0
                if (m_modbusClient && m_modbusClient->isConnected()) {
                    bool ok1 = m_modbusClient->writeCoil(ModbusAddress::MZone::UpperComputerPulseSignal, ModbusAddress::CoilOn);
                    qDebug() << "[PULSE] Set M" << ModbusAddress::MZone::UpperComputerPulseSignal << "= ON result:" << ok1;
                    QTimer::singleShot(150, this, [this]() {
                        if (m_modbusClient && m_modbusClient->isConnected()) {
                            bool ok0 = m_modbusClient->writeCoil(ModbusAddress::MZone::UpperComputerPulseSignal, ModbusAddress::CoilOff);
                            qDebug() << "[PULSE] Set M" << ModbusAddress::MZone::UpperComputerPulseSignal << "= OFF result:" << ok0;
                        }
                    });
                }
            } else {
                qWarning() << "[PULSE] Insert tablet_inspection_records FAILED.";
            }
            m_waitingForRisingEdge = false; // 等待下降沿
            qDebug() << "[PULSE] waitingForRisingEdge -> false (await falling edge).";
        }
        // 下降沿检测
        if (m_lastPulseValue && !value) {
            m_waitingForRisingEdge = true;
            qDebug() << "[PULSE] Falling edge detected (1->0). Ready for next capture.";
        }
        m_lastPulseValue = value;
    } else if (address == ModbusAddress::MZone::AutoRunStart) {
        // 监控M111变化：当M111从1变为0，停止轮询并关闭加载提示，然后开始M202轮询
        static bool lastM111 = false;
        bool current = value;
        qDebug() << "[START-POLL] M111 value=" << current << " last=" << lastM111;
        if (lastM111 && !current) {
            // 停止M111轮询，关闭加载提示
            if (m_startConfirmPollTimer && m_startConfirmPollTimer->isActive()) {
                m_startConfirmPollTimer->stop();
                qDebug() << "[START-POLL] M111 returned to 0, stop polling and close loading.";
            }
            if (m_loadingDialog) {
                m_loadingDialog->accept();
                m_loadingDialog->deleteLater();
                m_loadingDialog = nullptr;
            }
            // 然后才开始轮询M202
            if (!m_pulsePollTimer->isActive()) {
                m_pulsePollTimer->start();
                qDebug() << "[PULSE] Start polling M" << ModbusAddress::MZone::LowerComputerPulseSignal;
            }
        }
        lastM111 = current;
    } else if (address == ModbusAddress::MZone::AutoRunStop) {
        static bool lastM112 = false; bool current = value;
        qDebug() << "[STOP-POLL] M112 value=" << current << " last=" << lastM112;
        if (lastM112 && !current) { // 从1变0
            if (m_stopConfirmPollTimer && m_stopConfirmPollTimer->isActive()) {
                m_stopConfirmPollTimer->stop();
                qDebug() << "[STOP-POLL] M112 returned to 0, stop polling and close loading.";
            }
            if (m_stopLoadingDialog) {
                m_stopLoadingDialog->accept();
                m_stopLoadingDialog->deleteLater();
                m_stopLoadingDialog = nullptr;
            }
        }
        lastM112 = current;
    }
}

void MainPage::onPulsePollTimeout()
{
    if (!m_modbusClient || !m_modbusClient->isConnected()) {
        if (m_pulsePollTimer->isActive()) m_pulsePollTimer->stop();
        return;
    }
    if (!m_modbusClient->readCoil(ModbusAddress::MZone::LowerComputerPulseSignal)) {
        qDebug() << "读取 M" << ModbusAddress::MZone::LowerComputerPulseSignal << "请求发送失败";
    }
}
