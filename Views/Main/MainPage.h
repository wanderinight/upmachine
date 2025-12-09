#pragma once

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QFrame>
#include <QTimer>
#include <QMessageBox>
#include <QList>
#include <QFileDialog>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFile>
#include <QStandardPaths>
#include <QSettings>
#include <QShowEvent>
#include <QStackedWidget>
#include <QTableWidget>
#include "Models/Auth/DatabaseManager.h" // For UserInfo struct
#include "Models/Comm/ModbusTcpClient.h"
#include "Models/Hardware/HardwareAddressMapping.h"
#include "Views/Recipes/RecipeListDialog.h"

// Forward declaration
class PharmQCS;
class SettingsPage;

// 运行模式枚举
enum class OperationMode {
    Auto,       // 自动模式
    Manual,     // 手动模式
    Debug       // 调试模式
};

class MainPage : public QWidget
{
    Q_OBJECT

public:
    explicit MainPage(QWidget *parent = nullptr);
    ~MainPage();

    // Update user info display
    void setUserInfo(const UserInfo& userInfo);
    
    // Get Modbus connection status
    bool isModbusConnected() const;
    
    // PLC连接方法（供SettingsPage调用）
    void connectToPlc(const QString& ip, quint16 port, int unitId);
    void disconnectFromPlc();
    
    // 设置SettingsPage指针
    void setSettingsPage(SettingsPage* settingsPage);

public slots:
    // 运行模式切换槽函数（由SettingsPage信号触发）
    void onOperationModeChanged(const QString& mode);

signals:
    // PLC连接状态变化信号（发送给SettingsPage）
    void plcConnectionStateChanged(bool connected);

protected:
    void showEvent(QShowEvent* event) override;

private slots:
    void onStartClicked();
    void onStopClicked();
    void onConnectClicked();
    void onDisconnectClicked();
    void onModbusConnectionStateChanged(bool connected);
    void onModbusError(const QString& errorMessage);
    void onReadPlcData();  // 定时读取PLC数据
    void onHoldingRegisterRealReadCompleted(quint16 address, float value);  // 处理REAL类型数据读取完成
    void onOpenRecipeClicked();  // 打开配方按钮点击
    // 新增：线圈读取完成回调（用于轮询M202）
    void onCoilReadCompleted(quint16 address, bool value);
    // 新增：轮询定时器触发
    void onPulsePollTimeout();
    
    // 测量小节相关槽函数
    void onRefreshSectionClicked();     // 刷新测量小节数据
    void onSwitchToCurrentView();       // 切换到当前值视图
    void onSwitchToSectionView();       // 切换到测量小节视图

private:
    void setupUI();
    void initStyle();
    void updateConnectionStatus(bool connected);
    void readNextData();  // 读取下一个数据（串行读取）
    bool loadRecipeFromFile(const QString& filePath);  // 从文件加载配方信息
    void saveLastRecipePath(const QString& filePath);  // 保存上次选择的配方路径
    QString getLastRecipePath();  // 获取上次选择的配方路径
    void askToLoadLastRecipe();  // 询问用户是否加载上次打开的配方
    
    // 脉冲触发数据读取相关方法
    void startPulseTriggeredDataRead();  // 开始脉冲触发的数据读取（并行模式）
    void onPulseDataReadComplete();      // 脉冲触发的数据读取完成后处理
    void updateMeasurementDisplay(double weight, double thickness, double diameter, double hardness);  // 更新实时测量数据显示
    
    // 运行模式相关方法
    void updateUIForOperationMode();  // 根据当前运行模式更新UI
    QWidget* createMeasurementCard(const QString& title, const QString& unit, QLabel*& valueLabel, 
                                   QPushButton*& measureBtn, QPushButton*& zeroTareBtn);  // 创建测量数据卡片
    QString getRecordTypeString() const;  // 获取当前运行模式对应的记录类型字符串
    
    // 手动/调试模式下的单项测量方法
    void onManualMeasureWeight();      // 手动测量重量
    void onManualMeasureThickness();   // 手动测量厚度
    void onManualMeasureDiameter();    // 手动测量直径
    void onManualMeasureHardness();    // 手动测量硬度
    void startManualSingleRead(quint16 address, const QString& name);  // 开始手动单项数据读取
    void onManualSingleReadComplete(); // 手动单项数据读取完成后处理
    
    // 清零/去皮方法
    void onZeroTareWeight();           // 重量清零/去皮
    void onZeroTareThickness();        // 厚度清零/去皮
    void onZeroTareDiameter();         // 直径清零/去皮
    void onZeroTareHardness();         // 硬度清零/去皮
    
    // 测量小节相关方法
    void setupMeasurementDataSection();  // 设置实时测量数据区域（包含当前值和测量小节）
    void updateSectionData();            // 更新测量小节数据
    int calculateCurrentSectionIndex();  // 计算当前小节索引
    QDateTime getSectionStartTime(int sectionIndex);  // 获取指定小节的开始时间
    QDateTime getSectionEndTime(int sectionIndex);    // 获取指定小节的结束时间

    // 数据读取队列
    struct ReadRequest {
        quint16 address;
        QString name;
    };
    QList<ReadRequest> m_readQueue;
    int m_currentReadIndex;
    
    // 连接状态跟踪
    bool m_lastConnectionState;  // 上一次的连接状态，用于避免重复提示
    bool m_isAutoConnecting;  // 是否正在自动连接（登录后自动连接时为true）
    
    // 配方加载询问标志
    bool m_hasAskedToLoadRecipe;  // 是否已经询问过用户是否加载上次的配方
    
    // 脉冲触发数据读取相关
    bool m_isPulseTriggeredRead = false;  // 是否是脉冲触发的数据读取
    struct MeasurementData {
        double weight = 0.0;
        double thickness = 0.0;
        double diameter = 0.0;
        double hardness = 0.0;
        int readCount = 0;  // 已读取的数据项数量（并行读取时用于判断是否收集齐所有数据）
        void reset() {
            weight = thickness = diameter = hardness = 0.0;
            readCount = 0;
        }
    };
    MeasurementData m_pendingMeasurement;  // 待处理的测量数据（并行读取模式下收集数据）
    
    // 手动/调试模式单项测量相关
    bool m_isManualSingleRead = false;  // 是否是手动单项数据读取
    quint16 m_manualReadAddress = 0;    // 手动读取的地址
    QString m_manualReadName;           // 手动读取的数据名称
    double m_manualReadValue = 0.0;     // 手动读取的数据值
    
    // 零点值（手动/调试模式下使用，默认为0）
    double m_weightZeroPoint = 0.0;     // 重量零点
    double m_thicknessZeroPoint = 0.0;  // 厚度零点
    double m_diameterZeroPoint = 0.0;   // 直径零点
    double m_hardnessZeroPoint = 0.0;   // 硬度零点

    // 运行模式
    OperationMode m_operationMode = OperationMode::Auto;  // 默认自动模式

    // 测量小节相关成员
    QDateTime m_autoStartTime;           // 自动模式启动时间
    int m_detectionInterval = 30;        // 检测间隔（分钟），默认30分钟
    QStackedWidget* m_measurementStack;  // 当前值/测量小节切换容器
    QWidget* m_currentValueWidget;       // 当前值界面
    QWidget* m_sectionViewWidget;        // 测量小节界面
    QTableWidget* m_sectionTable;        // 测量小节数据表格
    QPushButton* m_switchToCurrentBtn;   // 切换到当前值按钮
    QPushButton* m_switchToSectionBtn;   // 切换到测量小节按钮
    QPushButton* m_refreshSectionBtn;    // 刷新测量小节按钮
    QLabel* m_sectionInfoLabel;          // 小节信息标签（显示当前小节号和时间范围）

    QTimer* m_dataReadTimer;  // 用于定时读取PLC数据
    // 新增：用于轮询M区202的定时器
    QTimer* m_pulsePollTimer; // 轮询脉冲
    bool m_lastPulseValue = false; // 上一次读取的M202值
    bool m_waitingForRisingEdge = false; // 是否等待0->1上升沿
    DatabaseManager* m_dbManager = nullptr; // 数据库管理器指针
    QString m_currentBatch; // 当前批次号（可由配方或用户输入设置）

    // Machine Parameters (Placeholders for now)
    QLineEdit* m_productNameEdit;
    QLineEdit* m_recipeEdit;
    QLineEdit* m_runModeEdit;
    QLineEdit* m_sampleRetentionEdit; // Yes/No
    QPushButton* m_openRecipeBtn;  // 打开配方按钮

    // Real-time Data - 数据标签
    QLabel* m_weightLabel;
    QLabel* m_thicknessLabel;
    QLabel* m_diameterLabel;
    QLabel* m_hardnessLabel;
    
    // Real-time Data - 手动/调试模式下的操作按钮
    QPushButton* m_weightMeasureBtn;
    QPushButton* m_weightZeroTareBtn;   // 清零/去皮合并按钮
    QPushButton* m_thicknessMeasureBtn;
    QPushButton* m_thicknessZeroTareBtn;
    QPushButton* m_diameterMeasureBtn;
    QPushButton* m_diameterZeroTareBtn;
    QPushButton* m_hardnessMeasureBtn;
    QPushButton* m_hardnessZeroTareBtn;
    
    // Real-time Data - 按钮容器（用于显示/隐藏）
    QWidget* m_weightButtonsWidget;
    QWidget* m_thicknessButtonsWidget;
    QWidget* m_diameterButtonsWidget;
    QWidget* m_hardnessButtonsWidget;
    
    QLabel* m_materialCupLabel;
    QLabel* m_sampleCupLabel;

    // Controls - 启动/停止按钮及其容器
    QPushButton* m_startBtn;
    QPushButton* m_stopBtn;
    QWidget* m_controlButtonsWidget;  // 启动/停止按钮容器
    
    // Modbus连接相关
    QPushButton* m_connectBtn;
    QPushButton* m_disconnectBtn;
    QLabel* m_connectionStatusLabel;
    ModbusTcpClient* m_modbusClient;
    
    // PLC连接参数
    static constexpr const char* PLC_IP = "192.168.1.88";
    static constexpr quint16 PLC_PORT = 502;
    static constexpr int PLC_UNIT_ID = 1;
    
    // 指向SettingsPage的指针
    SettingsPage* m_settingsPage;

    // 新增成员：用于轮询M111的定时器和加载中提示对话框
    QTimer* m_startConfirmPollTimer = nullptr; // 轮询M111的定时器
    QDialog* m_loadingDialog = nullptr;        // 启动加载中提示对话框
    QTimer* m_stopConfirmPollTimer = nullptr;  // 轮询M112的定时器
    QDialog* m_stopLoadingDialog = nullptr;    // 停止加载中提示对话框
};
