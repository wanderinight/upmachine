#pragma once

#include <QObject>
#include <QModbusTcpClient>
#include <QModbusReply>
#include <QModbusDevice>
#include <QString>
#include <QDebug>
#include <QMap>
#include <QVector>
#include <memory>

/**
 * @brief Modbus TCP客户端类，用于与PLC通信
 * 
 * 该类封装了Modbus TCP协议的基本操作，包括：
 * - 连接管理
 * - 读写线圈（M区，对应Coils）
 * - 读写保持寄存器（D区，对应Holding Registers）
 * - 支持INT、DINT、REAL等数据类型
 */
class ModbusTcpClient : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief 构造函数
     * @param parent 父对象
     */
    explicit ModbusTcpClient(QObject* parent = nullptr);
    
    /**
     * @brief 析构函数
     */
    ~ModbusTcpClient();

    /**
     * @brief 连接到PLC
     * @param ipAddress PLC的IP地址
     * @param port Modbus TCP端口（默认502）
     * @param unitId Modbus设备地址（默认1）
     * @return 是否成功发起连接
     */
    bool connectToPlc(const QString& ipAddress, quint16 port = 502, int unitId = 1);

    /**
     * @brief 断开与PLC的连接
     */
    void disconnectFromPlc();

    /**
     * @brief 检查是否已连接
     * @return true if connected
     */
    bool isConnected() const;

    /**
     * @brief 获取连接状态字符串
     * @return 状态描述
     */
    QString getConnectionStateString() const;

    // ==================== 线圈操作（M区）====================
    
    /**
     * @brief 读取单个线圈状态
     * @param address 线圈地址
     * @return 请求是否成功发送（结果通过信号返回）
     */
    bool readCoil(quint16 address);

    /**
     * @brief 读取多个线圈状态
     * @param startAddress 起始地址
     * @param count 数量
     * @return 请求是否成功发送（结果通过信号返回）
     */
    bool readCoils(quint16 startAddress, quint16 count);

    /**
     * @brief 写入单个线圈
     * @param address 线圈地址
     * @param value true=ON, false=OFF
     * @return 请求是否成功发送（结果通过信号返回）
     */
    bool writeCoil(quint16 address, bool value);

    // ==================== 保持寄存器操作（D区）====================
    
    /**
     * @brief 读取保持寄存器（INT类型，1个寄存器）
     * @param address 寄存器地址
     * @return 请求是否成功发送（结果通过信号返回）
     */
    bool readHoldingRegisterInt(quint16 address);

    /**
     * @brief 读取保持寄存器（DINT类型，2个寄存器）
     * @param address 寄存器起始地址
     * @return 请求是否成功发送（结果通过信号返回）
     */
    bool readHoldingRegisterDInt(quint16 address);

    /**
     * @brief 读取保持寄存器（REAL类型，2个寄存器）
     * @param address 寄存器起始地址
     * @return 请求是否成功发送（结果通过信号返回）
     */
    bool readHoldingRegisterReal(quint16 address);

    /**
     * @brief 读取多个保持寄存器
     * @param startAddress 起始地址
     * @param count 寄存器数量
     * @return 请求是否成功发送（结果通过信号返回）
     */
    bool readHoldingRegisters(quint16 startAddress, quint16 count);

    /**
     * @brief 写入单个保持寄存器（INT类型）
     * @param address 寄存器地址
     * @param value 要写入的值
     * @return 请求是否成功发送（结果通过信号返回）
     */
    bool writeHoldingRegisterInt(quint16 address, qint16 value);

    /**
     * @brief 写入保持寄存器（DINT类型，2个寄存器）
     * @param address 寄存器起始地址
     * @param value 要写入的值
     * @return 请求是否成功发送（结果通过信号返回）
     */
    bool writeHoldingRegisterDInt(quint16 address, qint32 value);

    /**
     * @brief 写入保持寄存器（REAL类型，2个寄存器）
     * @param address 寄存器起始地址
     * @param value 要写入的值
     * @return 请求是否成功发送（结果通过信号返回）
     */
    bool writeHoldingRegisterReal(quint16 address, float value);

    /**
     * @brief 写入多个保持寄存器
     * @param startAddress 起始地址
     * @param values 要写入的值列表
     * @return 请求是否成功发送（结果通过信号返回）
     */
    bool writeHoldingRegisters(quint16 startAddress, const QVector<quint16>& values);

signals:
    /**
     * @brief 连接状态改变信号
     * @param connected true表示已连接，false表示已断开
     */
    void connectionStateChanged(bool connected);

    /**
     * @brief 线圈读取完成信号
     * @param address 线圈地址
     * @param value 线圈值
     */
    void coilReadCompleted(quint16 address, bool value);

    /**
     * @brief 多个线圈读取完成信号
     * @param startAddress 起始地址
     * @param values 线圈值列表
     */
    void coilsReadCompleted(quint16 startAddress, const QVector<bool>& values);

    /**
     * @brief 线圈写入完成信号
     * @param address 线圈地址
     * @param success 是否成功
     */
    void coilWriteCompleted(quint16 address, bool success);

    /**
     * @brief 保持寄存器读取完成信号（INT类型）
     * @param address 寄存器地址
     * @param value 读取的值
     */
    void holdingRegisterIntReadCompleted(quint16 address, qint16 value);

    /**
     * @brief 保持寄存器读取完成信号（DINT类型）
     * @param address 寄存器地址
     * @param value 读取的值
     */
    void holdingRegisterDIntReadCompleted(quint16 address, qint32 value);

    /**
     * @brief 保持寄存器读取完成信号（REAL类型）
     * @param address 寄存器地址
     * @param value 读取的值
     */
    void holdingRegisterRealReadCompleted(quint16 address, float value);

    /**
     * @brief 多个保持寄存器读取完成信号
     * @param startAddress 起始地址
     * @param values 寄存器值列表
     */
    void holdingRegistersReadCompleted(quint16 startAddress, const QVector<quint16>& values);

    /**
     * @brief 保持寄存器写入完成信号
     * @param address 寄存器地址
     * @param success 是否成功
     */
    void holdingRegisterWriteCompleted(quint16 address, bool success);

    /**
     * @brief 错误信号
     * @param errorMessage 错误信息
     */
    void errorOccurred(const QString& errorMessage);

private slots:
    /**
     * @brief 处理连接状态变化
     * @param state 新的连接状态
     */
    void onStateChanged(QModbusDevice::State state);

    /**
     * @brief 处理错误发生
     * @param error 错误类型
     */
    void onErrorOccurred(QModbusDevice::Error error);

    /**
     * @brief 处理读取完成
     */
    void onReadReady();

    /**
     * @brief 处理写入完成
     */
    void onWriteReady();

private:
    /**
     * @brief 转换DINT（32位整数）到两个16位寄存器值
     * @param value 32位整数
     * @return 两个16位寄存器值
     */
    QVector<quint16> dIntToRegisters(qint32 value);

    /**
     * @brief 从两个16位寄存器值转换为DINT（32位整数）
     * @param registers 寄存器值
     * @return 32位整数
     */
    qint32 registersToDInt(const QVector<quint16>& registers);

    /**
     * @brief 转换REAL（浮点数）到两个16位寄存器值
     * @param value 浮点数
     * @return 两个16位寄存器值
     */
    QVector<quint16> realToRegisters(float value);

    /**
     * @brief 从两个16位寄存器值转换为REAL（浮点数）
     * @param registers 寄存器值
     * @return 浮点数
     */
    float registersToReal(const QVector<quint16>& registers);

    // Modbus客户端对象
    QModbusTcpClient* m_modbusClient;

    // 当前的Unit ID
    int m_currentUnitId;

    // 用于跟踪请求类型的枚举
    enum class RequestType {
        ReadCoil,
        ReadCoils,
        WriteCoil,
        ReadHoldingRegisterInt,
        ReadHoldingRegisterDInt,
        ReadHoldingRegisterReal,
        ReadHoldingRegisters,
        WriteHoldingRegisterInt,
        WriteHoldingRegisterDInt,
        WriteHoldingRegisterReal,
        WriteHoldingRegisters
    };

    // 存储当前请求信息
    struct RequestInfo {
        RequestType type;
        quint16 address;
        quint16 count;
    };

    // 请求映射表（reply指针 -> 请求信息）
    QMap<QModbusReply*, RequestInfo> m_pendingRequests;
};
