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
#include <QStackedWidget>
#include <QTableWidget>
#include <QHeaderView>

MainPage::MainPage(QWidget *parent)
    : QWidget(parent)
    , m_modbusClient(nullptr)
    , m_currentReadIndex(0)
    , m_lastConnectionState(false)
    , m_isAutoConnecting(false)
    , m_hasAskedToLoadRecipe(false)
    , m_operationMode(OperationMode::Auto)  // 默认自动模式
    , m_settingsPage(nullptr)
    , m_weightMeasureBtn(nullptr)
    , m_weightZeroTareBtn(nullptr)
    , m_thicknessMeasureBtn(nullptr)
    , m_thicknessZeroTareBtn(nullptr)
    , m_diameterMeasureBtn(nullptr)
    , m_diameterZeroTareBtn(nullptr)
    , m_hardnessMeasureBtn(nullptr)
    , m_hardnessZeroTareBtn(nullptr)
    , m_weightButtonsWidget(nullptr)
    , m_thicknessButtonsWidget(nullptr)
    , m_diameterButtonsWidget(nullptr)
    , m_hardnessButtonsWidget(nullptr)
    , m_controlButtonsWidget(nullptr)
    , m_detectionInterval(30)  // 默认30分钟
    , m_measurementStack(nullptr)
    , m_currentValueWidget(nullptr)
    , m_sectionViewWidget(nullptr)
    , m_sectionTable(nullptr)
    , m_switchToCurrentBtn(nullptr)
    , m_switchToSectionBtn(nullptr)
    , m_refreshSectionBtn(nullptr)
    , m_sectionInfoLabel(nullptr)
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
    
    // 初始化UI显示为自动模式
    updateUIForOperationMode();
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

    // --- Real-time Data Section (使用新的设置方法) ---
    setupMeasurementDataSection();
    mainLayout->addWidget(m_measurementStack->parentWidget()); // 添加包含切换按钮的容器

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
    
    // --- Control Buttons (启动/停止按钮容器) ---
    m_controlButtonsWidget = new QWidget(this);
    QHBoxLayout* btnLayout = new QHBoxLayout(m_controlButtonsWidget);
    btnLayout->setContentsMargins(0, 0, 0, 0);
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

    mainLayout->addWidget(m_controlButtonsWidget);
    
    // Connect buttons
    connect(m_startBtn, &QPushButton::clicked, this, &MainPage::onStartClicked);
    connect(m_stopBtn, &QPushButton::clicked, this, &MainPage::onStopClicked);
    connect(m_connectBtn, &QPushButton::clicked, this, &MainPage::onConnectClicked);
    connect(m_disconnectBtn, &QPushButton::clicked, this, &MainPage::onDisconnectClicked);
    
    // 连接手动/调试模式下的测量按钮信号
    connect(m_weightMeasureBtn, &QPushButton::clicked, this, &MainPage::onManualMeasureWeight);
    connect(m_thicknessMeasureBtn, &QPushButton::clicked, this, &MainPage::onManualMeasureThickness);
    connect(m_diameterMeasureBtn, &QPushButton::clicked, this, &MainPage::onManualMeasureDiameter);
    connect(m_hardnessMeasureBtn, &QPushButton::clicked, this, &MainPage::onManualMeasureHardness);
    
    // 连接清零/去皮按钮信号
    connect(m_weightZeroTareBtn, &QPushButton::clicked, this, &MainPage::onZeroTareWeight);
    connect(m_thicknessZeroTareBtn, &QPushButton::clicked, this, &MainPage::onZeroTareThickness);
    connect(m_diameterZeroTareBtn, &QPushButton::clicked, this, &MainPage::onZeroTareDiameter);
    connect(m_hardnessZeroTareBtn, &QPushButton::clicked, this, &MainPage::onZeroTareHardness);
}

// 设置实时测量数据区域（包含当前值和测量小节两个视图）
void MainPage::setupMeasurementDataSection()
{
    // 创建外层容器（包含切换按钮和堆叠窗口）
    QGroupBox* dataGroup = new QGroupBox("实时测量数据", this);
    QVBoxLayout* dataGroupLayout = new QVBoxLayout(dataGroup);
    dataGroupLayout->setContentsMargins(15, 20, 15, 15);
    dataGroupLayout->setSpacing(10);
    
    // --- 视图切换按钮区域（仅自动模式显示） ---
    QWidget* switchBtnWidget = new QWidget(this);
    switchBtnWidget->setObjectName("switchBtnWidget");
    QHBoxLayout* switchLayout = new QHBoxLayout(switchBtnWidget);
    switchLayout->setContentsMargins(0, 0, 0, 5);
    switchLayout->setSpacing(10);
    
    m_switchToCurrentBtn = new QPushButton("当前值", this);
    m_switchToCurrentBtn->setFixedSize(80, 28);
    m_switchToCurrentBtn->setCheckable(true);
    m_switchToCurrentBtn->setChecked(true);
    
    m_switchToSectionBtn = new QPushButton("测量小节", this);
    m_switchToSectionBtn->setFixedSize(80, 28);
    m_switchToSectionBtn->setCheckable(true);
    
    QString switchBtnStyle = 
        "QPushButton {"
        "  background-color: #F0F0F0;"
        "  color: #666;"
        "  font-size: 12px;"
        "  font-weight: 500;"
        "  border: 1px solid #D9D9D9;"
        "  border-radius: 4px;"
        "}"
        "QPushButton:hover {"
        "  background-color: #E8E8E8;"
        "}"
        "QPushButton:checked {"
        "  background-color: #0050B3;"
        "  color: white;"
        "  border: 1px solid #0050B3;"
        "}";
    m_switchToCurrentBtn->setStyleSheet(switchBtnStyle);
    m_switchToSectionBtn->setStyleSheet(switchBtnStyle);
    
    switchLayout->addWidget(m_switchToCurrentBtn);
    switchLayout->addWidget(m_switchToSectionBtn);
    switchLayout->addStretch();
    
    connect(m_switchToCurrentBtn, &QPushButton::clicked, this, &MainPage::onSwitchToCurrentView);
    connect(m_switchToSectionBtn, &QPushButton::clicked, this, &MainPage::onSwitchToSectionView);
    
    dataGroupLayout->addWidget(switchBtnWidget);
    
    // --- 堆叠窗口（切换当前值/测量小节视图） ---
    m_measurementStack = new QStackedWidget(this);
    
    // === 当前值视图 ===
    m_currentValueWidget = new QWidget(this);
    QGridLayout* currentLayout = new QGridLayout(m_currentValueWidget);
    currentLayout->setContentsMargins(0, 0, 0, 0);
    currentLayout->setSpacing(15);
    
    // 使用createMeasurementCard方法创建测量卡片
    currentLayout->addWidget(createMeasurementCard("重量", "mg", m_weightLabel, 
                          m_weightMeasureBtn, m_weightZeroTareBtn), 0, 0);
    currentLayout->addWidget(createMeasurementCard("厚度", "mm", m_thicknessLabel, 
                          m_thicknessMeasureBtn, m_thicknessZeroTareBtn), 0, 1);
    currentLayout->addWidget(createMeasurementCard("直径", "mm", m_diameterLabel, 
                          m_diameterMeasureBtn, m_diameterZeroTareBtn), 0, 2);
    currentLayout->addWidget(createMeasurementCard("硬度", "N", m_hardnessLabel, 
                          m_hardnessMeasureBtn, m_hardnessZeroTareBtn), 0, 3);
    
    m_measurementStack->addWidget(m_currentValueWidget);
    
    // === 测量小节视图 ===
    m_sectionViewWidget = new QWidget(this);
    QVBoxLayout* sectionLayout = new QVBoxLayout(m_sectionViewWidget);
    sectionLayout->setContentsMargins(0, 0, 0, 0);
    sectionLayout->setSpacing(10);
    
    // 小节信息和刷新按钮区域
    QWidget* sectionHeaderWidget = new QWidget(this);
    QHBoxLayout* sectionHeaderLayout = new QHBoxLayout(sectionHeaderWidget);
    sectionHeaderLayout->setContentsMargins(0, 0, 0, 0);
    sectionHeaderLayout->setSpacing(15);
    
    m_sectionInfoLabel = new QLabel("小节: -- | 时间范围: -- 至 --", this);
    m_sectionInfoLabel->setStyleSheet("color: #666; font-size: 12px;");
    
    m_refreshSectionBtn = new QPushButton("刷新", this);
    m_refreshSectionBtn->setFixedSize(60, 26);
    m_refreshSectionBtn->setStyleSheet(
        "QPushButton {"
        "  background-color: #1890FF;"
        "  color: white;"
        "  font-size: 12px;"
        "  font-weight: bold;"
        "  border: none;"
        "  border-radius: 4px;"
        "}"
        "QPushButton:hover {"
        "  background-color: #40A9FF;"
        "}"
        "QPushButton:pressed {"
        "  background-color: #096DD9;"
        "}"
    );
    connect(m_refreshSectionBtn, &QPushButton::clicked, this, &MainPage::onRefreshSectionClicked);
    
    sectionHeaderLayout->addWidget(m_sectionInfoLabel);
    sectionHeaderLayout->addStretch();
    sectionHeaderLayout->addWidget(m_refreshSectionBtn);
    
    sectionLayout->addWidget(sectionHeaderWidget);
    
    // 测量小节数据表格
    m_sectionTable = new QTableWidget(this);
    m_sectionTable->setColumnCount(5);
    m_sectionTable->setHorizontalHeaderLabels({"序号", "重量(mg)", "厚度(mm)", "直径(mm)", "硬度(N)"});
    m_sectionTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_sectionTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_sectionTable->setAlternatingRowColors(true);
    m_sectionTable->horizontalHeader()->setStretchLastSection(true);
    m_sectionTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_sectionTable->setMinimumHeight(150);
    
    // 启用滚动条
    m_sectionTable->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_sectionTable->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_sectionTable->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_sectionTable->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    
    m_sectionTable->setStyleSheet(
        "QTableWidget {"
        "  background-color: #FAFAFA;"
        "  border: 1px solid #E8E8E8;"
        "  border-radius: 4px;"
        "  gridline-color: #E8E8E8;"
        "}"
        "QTableWidget::item {"
        "  padding: 5px;"
        "}"
        "QHeaderView::section {"
        "  background-color: #F0F0F0;"
        "  color: #333;"
        "  font-weight: 600;"
        "  font-size: 12px;"
        "  border: none;"
        "  border-bottom: 1px solid #E8E8E8;"
        "  padding: 6px;"
        "}"
        "QScrollBar:vertical {"
        "  background: #F5F5F5;"
        "  width: 10px;"
        "  border-radius: 5px;"
        "  margin: 0px;"
        "}"
        "QScrollBar::handle:vertical {"
        "  background: #C0C0C0;"
        "  min-height: 30px;"
        "  border-radius: 5px;"
        "}"
        "QScrollBar::handle:vertical:hover {"
        "  background: #A0A0A0;"
        "}"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {"
        "  height: 0px;"
        "}"
        "QScrollBar:horizontal {"
        "  background: #F5F5F5;"
        "  height: 10px;"
        "  border-radius: 5px;"
        "  margin: 0px;"
        "}"
        "QScrollBar::handle:horizontal {"
        "  background: #C0C0C0;"
        "  min-width: 30px;"
        "  border-radius: 5px;"
        "}"
        "QScrollBar::handle:horizontal:hover {"
        "  background: #A0A0A0;"
        "}"
        "QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {"
        "  width: 0px;"
        "}"
    );
    
    sectionLayout->addWidget(m_sectionTable);
    
    m_measurementStack->addWidget(m_sectionViewWidget);
    
    // 默认显示当前值视图
    m_measurementStack->setCurrentIndex(0);
    
    dataGroupLayout->addWidget(m_measurementStack);
}

// 切换到当前值视图
void MainPage::onSwitchToCurrentView()
{
    m_switchToCurrentBtn->setChecked(true);
    m_switchToSectionBtn->setChecked(false);
    m_measurementStack->setCurrentIndex(0);
}

// 切换到测量小节视图
void MainPage::onSwitchToSectionView()
{
    m_switchToCurrentBtn->setChecked(false);
    m_switchToSectionBtn->setChecked(true);
    m_measurementStack->setCurrentIndex(1);
    
    // 切换时自动刷新数据
    updateSectionData();
}

// 刷新测量小节数据
void MainPage::onRefreshSectionClicked()
{
    updateSectionData();
}

// 计算当前小节索引
int MainPage::calculateCurrentSectionIndex()
{
    if (!m_autoStartTime.isValid()) {
        return 0;
    }
    
    QDateTime now = QDateTime::currentDateTime();
    qint64 elapsedMinutes = m_autoStartTime.secsTo(now) / 60;
    
    // 小节从1开始计数
    return static_cast<int>(elapsedMinutes / m_detectionInterval) + 1;
}

// 获取指定小节的开始时间
QDateTime MainPage::getSectionStartTime(int sectionIndex)
{
    if (!m_autoStartTime.isValid() || sectionIndex < 1) {
        return QDateTime();
    }
    
    // 小节从1开始，第1小节从启动时间开始
    return m_autoStartTime.addSecs((sectionIndex - 1) * m_detectionInterval * 60);
}

// 获取指定小节的结束时间
QDateTime MainPage::getSectionEndTime(int sectionIndex)
{
    if (!m_autoStartTime.isValid() || sectionIndex < 1) {
        return QDateTime();
    }
    
    return m_autoStartTime.addSecs(sectionIndex * m_detectionInterval * 60);
}

// 更新测量小节数据
void MainPage::updateSectionData()
{
    if (!m_sectionTable || !m_sectionInfoLabel || !m_dbManager) {
        return;
    }
    
    // 如果还没有启动（没有启动时间），尝试查询最近的数据
    if (!m_autoStartTime.isValid()) {
        // 使用当前时间往前推一个检测间隔作为查询范围
        QDateTime endTime = QDateTime::currentDateTime();
        QDateTime startTime = endTime.addSecs(-m_detectionInterval * 60);
        
        m_sectionInfoLabel->setText(QString("小节: -- | 时间范围: %1 至 %2 (最近数据)")
            .arg(startTime.toString("HH:mm:ss"))
            .arg(endTime.toString("HH:mm:ss")));
        
        // 从数据库查询最近的数据（不限制记录类型）
        QList<QVariantMap> records = m_dbManager->getInspectionRecordsByTimeRange(
            m_currentBatch, startTime, endTime, "");  // 空字符串表示不过滤类型
        
        // 更新表格
        m_sectionTable->setRowCount(records.size());
        
        for (int i = 0; i < records.size(); ++i) {
            const QVariantMap& record = records[i];
            
            // 序号
            QTableWidgetItem* indexItem = new QTableWidgetItem(QString::number(i + 1));
            indexItem->setTextAlignment(Qt::AlignCenter);
            m_sectionTable->setItem(i, 0, indexItem);
            
            // 重量
            QTableWidgetItem* weightItem = new QTableWidgetItem(
                QString::number(record["weight"].toDouble(), 'f', 2));
            weightItem->setTextAlignment(Qt::AlignCenter);
            m_sectionTable->setItem(i, 1, weightItem);
            
            // 厚度
            QTableWidgetItem* thicknessItem = new QTableWidgetItem(
                QString::number(record["thickness"].toDouble(), 'f', 2));
            thicknessItem->setTextAlignment(Qt::AlignCenter);
            m_sectionTable->setItem(i, 2, thicknessItem);
            
            // 直径
            QTableWidgetItem* diameterItem = new QTableWidgetItem(
                QString::number(record["diameter"].toDouble(), 'f', 2));
            diameterItem->setTextAlignment(Qt::AlignCenter);
            m_sectionTable->setItem(i, 3, diameterItem);
            
            // 硬度
            QTableWidgetItem* hardnessItem = new QTableWidgetItem(
                QString::number(record["hardness"].toDouble(), 'f', 2));
            hardnessItem->setTextAlignment(Qt::AlignCenter);
            m_sectionTable->setItem(i, 4, hardnessItem);
        }
        
        qDebug() << "[SECTION] Showing recent data with" << records.size() << "records";
        return;
    }
    
    // 计算当前小节
    int currentSection = calculateCurrentSectionIndex();
    QDateTime startTime = getSectionStartTime(currentSection);
    QDateTime endTime = getSectionEndTime(currentSection);
    
    // 更新小节信息标签
    m_sectionInfoLabel->setText(QString("小节: %1 | 时间范围: %2 至 %3")
        .arg(currentSection)
        .arg(startTime.toString("HH:mm:ss"))
        .arg(endTime.toString("HH:mm:ss")));
    
    // 从数据库查询当前小节的数据
    QList<QVariantMap> records = m_dbManager->getInspectionRecordsByTimeRange(
        m_currentBatch, startTime, endTime, "auto");
    
    // 更新表格
    m_sectionTable->setRowCount(records.size());
    
    for (int i = 0; i < records.size(); ++i) {
        const QVariantMap& record = records[i];
        
        // 序号
        QTableWidgetItem* indexItem = new QTableWidgetItem(QString::number(i + 1));
        indexItem->setTextAlignment(Qt::AlignCenter);
        m_sectionTable->setItem(i, 0, indexItem);
        
        // 重量
        QTableWidgetItem* weightItem = new QTableWidgetItem(
            QString::number(record["weight"].toDouble(), 'f', 2));
        weightItem->setTextAlignment(Qt::AlignCenter);
        m_sectionTable->setItem(i, 1, weightItem);
        
        // 厚度
        QTableWidgetItem* thicknessItem = new QTableWidgetItem(
            QString::number(record["thickness"].toDouble(), 'f', 2));
        thicknessItem->setTextAlignment(Qt::AlignCenter);
        m_sectionTable->setItem(i, 2, thicknessItem);
        
        // 直径
        QTableWidgetItem* diameterItem = new QTableWidgetItem(
            QString::number(record["diameter"].toDouble(), 'f', 2));
        diameterItem->setTextAlignment(Qt::AlignCenter);
        m_sectionTable->setItem(i, 3, diameterItem);
        
        // 硬度
        QTableWidgetItem* hardnessItem = new QTableWidgetItem(
            QString::number(record["hardness"].toDouble(), 'f', 2));
        hardnessItem->setTextAlignment(Qt::AlignCenter);
        m_sectionTable->setItem(i, 4, hardnessItem);
    }
    
    qDebug() << "[SECTION] Updated section" << currentSection << "with" << records.size() << "records";
}

// 创建测量数据卡片（包含数值显示和操作按钮）
QWidget* MainPage::createMeasurementCard(const QString& title, const QString& unit, QLabel*& valueLabel,
                                          QPushButton*& measureBtn, QPushButton*& zeroTareBtn)
{
    QFrame* frame = new QFrame(this);
    frame->setFrameStyle(QFrame::NoFrame);
    frame->setStyleSheet(
        "QFrame {"
        "  background-color: #FAFAFA;"
        "  border: 1px solid #E8E8E8;"
        "  border-radius: 6px;"
        "}"
    );
    frame->setMinimumHeight(120);
    
    QVBoxLayout* v = new QVBoxLayout(frame);
    v->setContentsMargins(12, 12, 12, 12);
    v->setSpacing(8);
    
    // 标题标签
    QLabel* titleLbl = new QLabel(QString("%1 (%2)").arg(title, unit), frame);
    titleLbl->setAlignment(Qt::AlignCenter);
    titleLbl->setStyleSheet("color: #666; font-size: 12px; font-weight: 500; border: none; background: transparent;");
    
    // 数值标签
    valueLabel = new QLabel("0.00", frame);
    valueLabel->setAlignment(Qt::AlignCenter);
    valueLabel->setStyleSheet("color: #0050B3; font-size: 28px; font-weight: bold; border: none; background: transparent;");
    
    v->addWidget(titleLbl);
    v->addWidget(valueLabel);
    
    // 按钮容器（手动/调试模式下显示）
    QWidget* buttonsWidget = new QWidget(frame);
    buttonsWidget->setStyleSheet("background: transparent; border: none;");
    QHBoxLayout* btnLayout = new QHBoxLayout(buttonsWidget);
    btnLayout->setContentsMargins(0, 5, 0, 0);
    btnLayout->setSpacing(5);
    
    // 创建操作按钮
    QString btnStyle = 
        "QPushButton {"
        "  background-color: #1890FF;"
        "  color: white;"
        "  font-size: 11px;"
        "  font-weight: bold;"
        "  border: none;"
        "  border-radius: 3px;"
        "  padding: 4px 8px;"
        "  min-width: 40px;"
        "}"
        "QPushButton:hover {"
        "  background-color: #40A9FF;"
        "}"
        "QPushButton:pressed {"
        "  background-color: #096DD9;"
        "}";
    
    measureBtn = new QPushButton("测量", buttonsWidget);
    measureBtn->setStyleSheet(btnStyle);
    
    zeroTareBtn = new QPushButton("清零/去皮", buttonsWidget);
    zeroTareBtn->setStyleSheet(btnStyle);
    
    btnLayout->addWidget(measureBtn);
    btnLayout->addWidget(zeroTareBtn);
    
    v->addWidget(buttonsWidget);
    v->addStretch();
    
    // 保存按钮容器的引用，用于显示/隐藏
    if (title == "重量") {
        m_weightButtonsWidget = buttonsWidget;
    } else if (title == "厚度") {
        m_thicknessButtonsWidget = buttonsWidget;
    } else if (title == "直径") {
        m_diameterButtonsWidget = buttonsWidget;
    } else if (title == "硬度") {
        m_hardnessButtonsWidget = buttonsWidget;
    }
    
    return frame;
}

// 运行模式切换槽函数
void MainPage::onOperationModeChanged(const QString& mode)
{
    qDebug() << "[MODE] Operation mode changed to:" << mode;
    
    if (mode == "自动模式") {
        m_operationMode = OperationMode::Auto;
    } else if (mode == "手动模式") {
        m_operationMode = OperationMode::Manual;
    } else if (mode == "调试模式") {
        m_operationMode = OperationMode::Debug;
    }
    
    updateUIForOperationMode();
}

// 根据当前运行模式更新UI
void MainPage::updateUIForOperationMode()
{
    bool isAutoMode = (m_operationMode == OperationMode::Auto);
    bool isManualOrDebug = (m_operationMode == OperationMode::Manual || m_operationMode == OperationMode::Debug);
    
    qDebug() << "[MODE] Updating UI for mode:" << static_cast<int>(m_operationMode) 
             << "isAutoMode:" << isAutoMode << "isManualOrDebug:" << isManualOrDebug;
    
    // 自动模式：显示启动/停止按钮，隐藏测量操作按钮
    // 手动/调试模式：隐藏启动/停止按钮，显示测量操作按钮
    
    // 控制启动/停止按钮的显示
    if (m_controlButtonsWidget) {
        m_controlButtonsWidget->setVisible(isAutoMode);
    }
    
    // 控制测量操作按钮的显示
    if (m_weightButtonsWidget) {
        m_weightButtonsWidget->setVisible(isManualOrDebug);
    }
    if (m_thicknessButtonsWidget) {
        m_thicknessButtonsWidget->setVisible(isManualOrDebug);
    }
    if (m_diameterButtonsWidget) {
        m_diameterButtonsWidget->setVisible(isManualOrDebug);
    }
    if (m_hardnessButtonsWidget) {
        m_hardnessButtonsWidget->setVisible(isManualOrDebug);
    }
    
    // 控制视图切换按钮的显示（仅自动模式显示）
    if (m_switchToCurrentBtn) {
        m_switchToCurrentBtn->setVisible(isAutoMode);
    }
    if (m_switchToSectionBtn) {
        m_switchToSectionBtn->setVisible(isAutoMode);
    }
    
    // 如果不是自动模式，切换到当前值视图
    if (!isAutoMode && m_measurementStack) {
        m_measurementStack->setCurrentIndex(0);
        if (m_switchToCurrentBtn) m_switchToCurrentBtn->setChecked(true);
        if (m_switchToSectionBtn) m_switchToSectionBtn->setChecked(false);
    }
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
    
    // 读取是否留样和备料信息，以及检测间隔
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
        // 读取检测间隔（分钟）
        if (basic.contains("interval") && basic["interval"].isDouble()) {
            m_detectionInterval = basic["interval"].toInt();
            if (m_detectionInterval <= 0) {
                m_detectionInterval = 30;  // 默认30分钟
            }
            qDebug() << "[RECIPE] Detection interval set to:" << m_detectionInterval << "minutes";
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
             << "备料杯号:" << (enableSpare ? QString::number(spareCupNo) : "未启用")
             << "检测间隔:" << m_detectionInterval << "分钟";
    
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
    
    // 记录启动时间（用于测量小节计算）
    m_autoStartTime = QDateTime::currentDateTime();
    qDebug() << "[START] Auto start time recorded:" << m_autoStartTime.toString("yyyy-MM-dd HH:mm:ss");
    qDebug() << "[START] Detection interval (minutes):" << m_detectionInterval;
    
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
        
        // 不再自动读取实时数据，数据读取将在点击启动按钮后开始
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
    
    // 注意：此函数已不再用于脉冲触发的数据读取
    // 脉冲触发的数据读取在 startPulseTriggeredDataRead() 中使用并行方式
    // 此函数保留用于其他可能的周期性数据读取需求
}

void MainPage::readNextData()
{
    // 串行读取下一个数据
    if (m_currentReadIndex >= m_readQueue.size()) {
        qDebug() << "[SERIAL-READ] All read requests completed, queue empty";
        return;
    }
    
    ReadRequest req = m_readQueue[m_currentReadIndex];
    qDebug() << "[SERIAL-READ] Reading" << req.name << "address:" << req.address 
             << "index:" << m_currentReadIndex << "/" << m_readQueue.size();
    
    bool ret = m_modbusClient->readHoldingRegisterReal(req.address);
    if (!ret) {
        qWarning() << "[SERIAL-READ] Failed to send read request for" << req.name;
        // 请求发送失败，恢复轮询
        m_isPulseTriggeredRead = false;
        m_pendingMeasurement.reset();
        m_readQueue.clear();
        m_currentReadIndex = 0;
        m_waitingForRisingEdge = true;
        m_lastPulseValue = false;
        if (!m_pulsePollTimer->isActive()) {
            m_pulsePollTimer->start();
        }
    }
}

void MainPage::onHoldingRegisterRealReadCompleted(quint16 address, float value)
{
    using namespace ModbusAddress::DZone;
    
    qDebug() << "收到数据读取完成信号 - 地址:" << address << "值:" << value 
             << "isPulseTriggered:" << m_isPulseTriggeredRead
             << "isManualSingleRead:" << m_isManualSingleRead;
    
    // 处理手动单项读取
    if (m_isManualSingleRead && address == m_manualReadAddress) {
        m_manualReadValue = static_cast<double>(value);
        qDebug() << "[MANUAL-READ]" << m_manualReadName << "received:" << value;
        onManualSingleReadComplete();
        return;
    }
    
    // 根据地址更新对应的数据（自动模式脉冲触发读取）
    if (address == FinalDataWeight) {
        if (m_isPulseTriggeredRead) {
            m_pendingMeasurement.weight = static_cast<double>(value);
            m_pendingMeasurement.readCount++;
            qDebug() << "[SERIAL-READ] Weight received:" << value << " readCount:" << m_pendingMeasurement.readCount;
        }
    }
    else if (address == FinalDataThickness) {
        if (m_isPulseTriggeredRead) {
            m_pendingMeasurement.thickness = static_cast<double>(value);
            m_pendingMeasurement.readCount++;
            qDebug() << "[SERIAL-READ] Thickness received:" << value << " readCount:" << m_pendingMeasurement.readCount;
        }
    }
    else if (address == FinalDataDiameter) {
        if (m_isPulseTriggeredRead) {
            m_pendingMeasurement.diameter = static_cast<double>(value);
            m_pendingMeasurement.readCount++;
            qDebug() << "[SERIAL-READ] Diameter received:" << value << " readCount:" << m_pendingMeasurement.readCount;
        }
    }
    else if (address == FinalDataHardness) {
        if (m_isPulseTriggeredRead) {
            m_pendingMeasurement.hardness = static_cast<double>(value);
            m_pendingMeasurement.readCount++;
            qDebug() << "[SERIAL-READ] Hardness received:" << value << " readCount:" << m_pendingMeasurement.readCount;
        }
    }
    else {
        qDebug() << "未处理的地址:" << address;
        return;
    }
    
    // 串行读取：继续读取下一个
    if (m_isPulseTriggeredRead) {
        m_currentReadIndex++;
        
        if (m_currentReadIndex < m_readQueue.size()) {
            // 延迟50ms再读取下一个，避免Modbus通信拥堵
            QTimer::singleShot(50, this, &MainPage::readNextData);
        } else {
            // 所有数据读取完成
            qDebug() << "[SERIAL-READ] All 4 data items received, processing complete data set";
            m_readQueue.clear();
            m_currentReadIndex = 0;
            
            if (m_pendingMeasurement.readCount == 4) {
                onPulseDataReadComplete();
            } else {
                qWarning() << "[SERIAL-READ] Data count mismatch, expected 4 but got" << m_pendingMeasurement.readCount;
                // 数据不完整，恢复轮询
                m_isPulseTriggeredRead = false;
                m_pendingMeasurement.reset();
                m_waitingForRisingEdge = true;
                m_lastPulseValue = false;
                if (!m_pulsePollTimer->isActive()) {
                    m_pulsePollTimer->start();
                }
            }
        }
    }
}

// 开始脉冲触发的数据读取（串行模式）
void MainPage::startPulseTriggeredDataRead()
{
    if (!m_modbusClient || !m_modbusClient->isConnected()) {
        qWarning() << "[PULSE-READ] Cannot read data: PLC not connected";
        // 如果连接断开，恢复轮询
        m_waitingForRisingEdge = true;
        m_lastPulseValue = false;
        if (!m_pulsePollTimer->isActive()) {
            m_pulsePollTimer->start();
        }
        return;
    }
    
    qDebug() << "[PULSE-READ] Starting pulse-triggered data read (SERIAL MODE)";
    
    // 标记为脉冲触发的读取
    m_isPulseTriggeredRead = true;
    m_pendingMeasurement.reset();
    
    // 初始化串行读取队列
    m_readQueue.clear();
    m_readQueue.append({ModbusAddress::DZone::FinalDataWeight, "重量"});      // D1102
    m_readQueue.append({ModbusAddress::DZone::FinalDataThickness, "厚度"});    // D1104
    m_readQueue.append({ModbusAddress::DZone::FinalDataDiameter, "直径"});     // D1106
    m_readQueue.append({ModbusAddress::DZone::FinalDataHardness, "硬度"});     // D1108
    m_currentReadIndex = 0;
    
    // 开始串行读取第一个数据
    readNextData();
}

// 获取当前运行模式对应的记录类型字符串
QString MainPage::getRecordTypeString() const
{
    switch (m_operationMode) {
        case OperationMode::Auto:
            return "auto";
        case OperationMode::Manual:
            return "manual";
        case OperationMode::Debug:
            return "debug";
        default:
            return "auto";
    }
}

// 脉冲触发的数据读取完成后处理
void MainPage::onPulseDataReadComplete()
{
    qDebug() << "[PULSE-READ] All data read complete. Processing...";
    qDebug() << "[PULSE-READ] Data: weight=" << m_pendingMeasurement.weight
             << " thickness=" << m_pendingMeasurement.thickness
             << " diameter=" << m_pendingMeasurement.diameter
             << " hardness=" << m_pendingMeasurement.hardness;
    
    // 1. 更新UI显示
    updateMeasurementDisplay(
        m_pendingMeasurement.weight,
        m_pendingMeasurement.thickness,
        m_pendingMeasurement.diameter,
        m_pendingMeasurement.hardness
    );
    
    // 2. 获取当前运行模式对应的记录类型
    QString recordType = getRecordTypeString();
    qDebug() << "[PULSE-READ] Record type:" << recordType;
    
    // 3. 存入数据库（包含记录类型）
    bool inserted = (m_dbManager && m_dbManager->insertTabletInspectionRecord(
        m_currentBatch,
        m_pendingMeasurement.weight,
        m_pendingMeasurement.thickness,
        m_pendingMeasurement.diameter,
        m_pendingMeasurement.hardness,
        recordType
    ));
    
    if (inserted) {
        qDebug() << "[PULSE-READ] Insert tablet_inspection_records SUCCESS.";
        // 4. 存储完毕后，向PLC发送确认信号：M201置1，150ms后置0
        if (m_modbusClient && m_modbusClient->isConnected()) {
            bool ok1 = m_modbusClient->writeCoil(ModbusAddress::MZone::UpperComputerPulseSignal, ModbusAddress::CoilOn);
            qDebug() << "[PULSE-READ] Set M" << ModbusAddress::MZone::UpperComputerPulseSignal << "= ON result:" << ok1;
            
            // 5. 150ms后将M201置0，并在M201 OFF后恢复M202轮询（不重置m_lastPulseValue，等待下降沿）
            QTimer::singleShot(150, this, [this]() {
                if (m_modbusClient && m_modbusClient->isConnected()) {
                    bool ok0 = m_modbusClient->writeCoil(ModbusAddress::MZone::UpperComputerPulseSignal, ModbusAddress::CoilOff);
                    qDebug() << "[PULSE-READ] Set M" << ModbusAddress::MZone::UpperComputerPulseSignal << "= OFF result:" << ok0;
                }
                
                // 6. M201设置为OFF后，恢复M202轮询
                // 关键修复：不重置m_lastPulseValue，保持上一次读取的值
                // 这样即使M202仍然是高电平，也不会检测到上升沿
                // 只有等待M202变为低电平(下降沿)后，再变为高电平时才会触发
                m_waitingForRisingEdge = true;  // 准备检测下一次上升沿
                // 不修改 m_lastPulseValue，保持为true，等待下降沿
                
                if (!m_pulsePollTimer->isActive()) {
                    m_pulsePollTimer->start();
                    qDebug() << "[PULSE-READ] M201 OFF complete. M202 polling resumed. Waiting for falling edge then rising edge.";
                }
            });
        }
    } else {
        qWarning() << "[PULSE-READ] Insert tablet_inspection_records FAILED.";
        // 如果数据库插入失败，也需要恢复轮询
        m_waitingForRisingEdge = true;
        // 不修改 m_lastPulseValue，保持上一次的值
        if (!m_pulsePollTimer->isActive()) {
            m_pulsePollTimer->start();
            qDebug() << "[PULSE-READ] Database insert failed. M202 polling resumed.";
        }
    }
    
    // 7. 重置标志
    m_isPulseTriggeredRead = false;
    m_pendingMeasurement.reset();
}

// 更新实时测量数据显示
void MainPage::updateMeasurementDisplay(double weight, double thickness, double diameter, double hardness)
{
    m_weightLabel->setText(QString::number(weight, 'f', 2));
    m_thicknessLabel->setText(QString::number(thickness, 'f', 2));
    m_diameterLabel->setText(QString::number(diameter, 'f', 2));
    m_hardnessLabel->setText(QString::number(hardness, 'f', 2));
    
    qDebug() << "[UI] Updated measurement display - Weight:" << weight
             << " Thickness:" << thickness
             << " Diameter:" << diameter
             << " Hardness:" << hardness;
}

void MainPage::connectToPlc(const QString& ip, quint16 port, int unitId)
{
    if (!m_modbusClient) {
        QMessageBox::warning(this, "连接失败", "Modbus客户端未初始化");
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
            qDebug() << "[PULSE] Rising edge detected (0->1). Stopping M202 polling and starting data read.";
            
            // 1. 立即更新状态标志，防止重复触发
            m_waitingForRisingEdge = false;
            
            // 2. 停止M202轮询
            if (m_pulsePollTimer && m_pulsePollTimer->isActive()) {
                m_pulsePollTimer->stop();
                qDebug() << "[PULSE] M202 polling timer stopped.";
            }
            
            // 3. 延迟一小段时间再发送数据读取请求，避免Modbus通信拥塞
            QTimer::singleShot(50, this, [this]() {
                startPulseTriggeredDataRead();
            });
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
            // 延迟一小段时间再开始M202轮询，避免与其他请求冲突
            QTimer::singleShot(100, this, [this]() {
                if (!m_pulsePollTimer->isActive()) {
                    m_pulsePollTimer->start();
                    qDebug() << "[PULSE] Start polling M" << ModbusAddress::MZone::LowerComputerPulseSignal;
                }
            });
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

// ==================== 手动/调试模式下的单项测量方法 ====================

// 手动测量重量
void MainPage::onManualMeasureWeight()
{
    qDebug() << "[MANUAL] Weight measure button clicked";
    startManualSingleRead(ModbusAddress::DZone::FinalDataWeight, "重量");
}

// 手动测量厚度
void MainPage::onManualMeasureThickness()
{
    qDebug() << "[MANUAL] Thickness measure button clicked";
    startManualSingleRead(ModbusAddress::DZone::FinalDataThickness, "厚度");
}

// 手动测量直径
void MainPage::onManualMeasureDiameter()
{
    qDebug() << "[MANUAL] Diameter measure button clicked";
    startManualSingleRead(ModbusAddress::DZone::FinalDataDiameter, "直径");
}

// 手动测量硬度
void MainPage::onManualMeasureHardness()
{
    qDebug() << "[MANUAL] Hardness measure button clicked";
    startManualSingleRead(ModbusAddress::DZone::FinalDataHardness, "硬度");
}

// 开始手动单项数据读取
void MainPage::startManualSingleRead(quint16 address, const QString& name)
{
    // 检查是否是手动或调试模式
    if (m_operationMode == OperationMode::Auto) {
        qWarning() << "[MANUAL-READ] Cannot manual read in Auto mode";
        QMessageBox::warning(this, "模式错误", "自动模式下不能手动测量，请切换到手动或调试模式。");
        return;
    }
    
    // 检查PLC连接
    if (!m_modbusClient || !m_modbusClient->isConnected()) {
        qWarning() << "[MANUAL-READ] PLC not connected";
        QMessageBox::warning(this, "未连接", "PLC未连接，无法读取数据。");
        return;
    }
    
    // 检查是否已有读取正在进行
    if (m_isManualSingleRead || m_isPulseTriggeredRead) {
        qWarning() << "[MANUAL-READ] Another read operation is in progress";
        QMessageBox::warning(this, "操作中", "正在读取数据，请稍后再试。");
        return;
    }
    
    qDebug() << "[MANUAL-READ] Starting manual single read for" << name << "address:" << address;
    
    // 设置手动读取状态
    m_isManualSingleRead = true;
    m_manualReadAddress = address;
    m_manualReadName = name;
    m_manualReadValue = 0.0;
    
    // 发送读取请求
    bool ret = m_modbusClient->readHoldingRegisterReal(address);
    if (!ret) {
        qWarning() << "[MANUAL-READ] Failed to send read request for" << name;
        m_isManualSingleRead = false;
        QMessageBox::warning(this, "读取失败", QString("发送%1读取请求失败。").arg(name));
    }
}

// 手动单项数据读取完成后处理
void MainPage::onManualSingleReadComplete()
{
    qDebug() << "[MANUAL-READ] Single read complete for" << m_manualReadName << "raw value:" << m_manualReadValue;
    
    // 1. 根据读取的数据类型，减去对应的零点值，计算实际显示值
    double weight = 0.0, thickness = 0.0, diameter = 0.0, hardness = 0.0;
    double displayValue = 0.0;
    
    using namespace ModbusAddress::DZone;
    if (m_manualReadAddress == FinalDataWeight) {
        displayValue = m_manualReadValue - m_weightZeroPoint;
        weight = displayValue;
        m_weightLabel->setText(QString::number(displayValue, 'f', 2));
        qDebug() << "[MANUAL-READ] Weight: raw=" << m_manualReadValue 
                 << " zero=" << m_weightZeroPoint << " display=" << displayValue;
    } else if (m_manualReadAddress == FinalDataThickness) {
        displayValue = m_manualReadValue - m_thicknessZeroPoint;
        thickness = displayValue;
        m_thicknessLabel->setText(QString::number(displayValue, 'f', 2));
        qDebug() << "[MANUAL-READ] Thickness: raw=" << m_manualReadValue 
                 << " zero=" << m_thicknessZeroPoint << " display=" << displayValue;
    } else if (m_manualReadAddress == FinalDataDiameter) {
        displayValue = m_manualReadValue - m_diameterZeroPoint;
        diameter = displayValue;
        m_diameterLabel->setText(QString::number(displayValue, 'f', 2));
        qDebug() << "[MANUAL-READ] Diameter: raw=" << m_manualReadValue 
                 << " zero=" << m_diameterZeroPoint << " display=" << displayValue;
    } else if (m_manualReadAddress == FinalDataHardness) {
        displayValue = m_manualReadValue - m_hardnessZeroPoint;
        hardness = displayValue;
        m_hardnessLabel->setText(QString::number(displayValue, 'f', 2));
        qDebug() << "[MANUAL-READ] Hardness: raw=" << m_manualReadValue 
                 << " zero=" << m_hardnessZeroPoint << " display=" << displayValue;
    }
    
    qDebug() << "[MANUAL-READ] UI updated for" << m_manualReadName << "display value:" << displayValue;
    
    // 2. 获取当前运行模式对应的记录类型
    QString recordType = getRecordTypeString();
    qDebug() << "[MANUAL-READ] Record type:" << recordType;
    
    // 3. 存入数据库（保存的是减去零点后的计算值，其他数据为0）
    bool inserted = (m_dbManager && m_dbManager->insertTabletInspectionRecord(
        m_currentBatch,
        weight,
        thickness,
        diameter,
        hardness,
        recordType
    ));
    
    if (inserted) {
        qDebug() << "[MANUAL-READ] Insert tablet_inspection_records SUCCESS - " << m_manualReadName << ": " << displayValue;
    } else {
        qWarning() << "[MANUAL-READ] Insert tablet_inspection_records FAILED.";
        QMessageBox::warning(this, "保存失败", "数据保存到数据库失败。");
    }
    
    // 4. 重置手动读取状态
    m_isManualSingleRead = false;
    m_manualReadAddress = 0;
    m_manualReadName.clear();
    m_manualReadValue = 0.0;
}

// ==================== 清零/去皮方法 ====================

// 重量清零/去皮
void MainPage::onZeroTareWeight()
{
    // 检查是否是手动或调试模式
    if (m_operationMode == OperationMode::Auto) {
        qWarning() << "[ZERO-TARE] Cannot zero/tare in Auto mode";
        QMessageBox::warning(this, "模式错误", "自动模式下不能清零/去皮，请切换到手动或调试模式。");
        return;
    }
    
    // 获取当前显示值
    bool ok;
    double currentValue = m_weightLabel->text().toDouble(&ok);
    if (!ok) {
        currentValue = 0.0;
    }
    
    // 计算新的零点值：当前零点 + 当前显示值
    m_weightZeroPoint += currentValue;
    
    // 将显示值设为0
    m_weightLabel->setText("0.00");
    
    qDebug() << "[ZERO-TARE] Weight zero point set to:" << m_weightZeroPoint 
             << "(added current display:" << currentValue << ")";
}

// 厚度清零/去皮
void MainPage::onZeroTareThickness()
{
    // 检查是否是手动或调试模式
    if (m_operationMode == OperationMode::Auto) {
        qWarning() << "[ZERO-TARE] Cannot zero/tare in Auto mode";
        QMessageBox::warning(this, "模式错误", "自动模式下不能清零/去皮，请切换到手动或调试模式。");
        return;
    }
    
    // 获取当前显示值
    bool ok;
    double currentValue = m_thicknessLabel->text().toDouble(&ok);
    if (!ok) {
        currentValue = 0.0;
    }
    
    // 计算新的零点值：当前零点 + 当前显示值
    m_thicknessZeroPoint += currentValue;
    
    // 将显示值设为0
    m_thicknessLabel->setText("0.00");
    
    qDebug() << "[ZERO-TARE] Thickness zero point set to:" << m_thicknessZeroPoint 
             << "(added current display:" << currentValue << ")";
}

// 直径清零/去皮
void MainPage::onZeroTareDiameter()
{
    // 检查是否是手动或调试模式
    if (m_operationMode == OperationMode::Auto) {
        qWarning() << "[ZERO-TARE] Cannot zero/tare in Auto mode";
        QMessageBox::warning(this, "模式错误", "自动模式下不能清零/去皮，请切换到手动或调试模式。");
        return;
    }
    
    // 获取当前显示值
    bool ok;
    double currentValue = m_diameterLabel->text().toDouble(&ok);
    if (!ok) {
        currentValue = 0.0;
    }
    
    // 计算新的零点值：当前零点 + 当前显示值
    m_diameterZeroPoint += currentValue;
    
    // 将显示值设为0
    m_diameterLabel->setText("0.00");
    
    qDebug() << "[ZERO-TARE] Diameter zero point set to:" << m_diameterZeroPoint 
             << "(added current display:" << currentValue << ")";
}

// 硬度清零/去皮
void MainPage::onZeroTareHardness()
{
    // 检查是否是手动或调试模式
    if (m_operationMode == OperationMode::Auto) {
        qWarning() << "[ZERO-TARE] Cannot zero/tare in Auto mode";
        QMessageBox::warning(this, "模式错误", "自动模式下不能清零/去皮，请切换到手动或调试模式。");
        return;
    }
    
    // 获取当前显示值
    bool ok;
    double currentValue = m_hardnessLabel->text().toDouble(&ok);
    if (!ok) {
        currentValue = 0.0;
    }
    
    // 计算新的零点值：当前零点 + 当前显示值
    m_hardnessZeroPoint += currentValue;
    
    // 将显示值设为0
    m_hardnessLabel->setText("0.00");
    
    qDebug() << "[ZERO-TARE] Hardness zero point set to:" << m_hardnessZeroPoint 
             << "(added current display:" << currentValue << ")";
}
