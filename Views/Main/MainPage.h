#pragma once

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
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
#include "Models/Auth/DatabaseManager.h" // For UserInfo struct
#include "Models/Comm/ModbusTcpClient.h"
#include "Models/Hardware/HardwareAddressMapping.h"
#include "Views/Recipes/RecipeListDialog.h"

// Forward declaration
class PharmQCS;
class SettingsPage;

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

private:
    void setupUI();
    void initStyle();
    void updateConnectionStatus(bool connected);
    void readNextData();  // 读取下一个数据（串行读取）
    bool loadRecipeFromFile(const QString& filePath);  // 从文件加载配方信息
    void saveLastRecipePath(const QString& filePath);  // 保存上次选择的配方路径
    QString getLastRecipePath();  // 获取上次选择的配方路径
    void askToLoadLastRecipe();  // 询问用户是否加载上次打开的配方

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

    // Real-time Data
    QLabel* m_weightLabel;
    QLabel* m_thicknessLabel;
    QLabel* m_diameterLabel;
    QLabel* m_hardnessLabel;
    
    QLabel* m_materialCupLabel;
    QLabel* m_sampleCupLabel;

    // Controls
    QPushButton* m_startBtn;
    QPushButton* m_stopBtn;
    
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
