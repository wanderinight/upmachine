#include "ModbusTcpClient.h"
#include <QModbusDataUnit>
#include <QModbusTcpClient>
#include <QModbusReply>
#include <QMessageBox>
#include <QDebug>
#include <QEventLoop>
#include <QTimer>
#include <QVariant>
#include <QNetworkProxy>

ModbusTcpClient::ModbusTcpClient(QObject* parent)
    : QObject(parent)
    , m_modbusClient(nullptr)
    , m_currentUnitId(1)
{
    // 禁用全局代理，Modbus TCP需要直接连接
    QNetworkProxy::setApplicationProxy(QNetworkProxy::NoProxy);
    
    // 创建Modbus TCP客户端
    m_modbusClient = new QModbusTcpClient(this);
    
    qDebug() << "Modbus客户端已创建，代理已禁用";
    
    // 连接状态变化信号
    connect(m_modbusClient, &QModbusClient::stateChanged,
            this, &ModbusTcpClient::onStateChanged);
    
    // 连接错误信号
    connect(m_modbusClient, &QModbusDevice::errorOccurred,
            this, &ModbusTcpClient::onErrorOccurred);
}

ModbusTcpClient::~ModbusTcpClient()
{
    disconnectFromPlc();
}

bool ModbusTcpClient::connectToPlc(const QString& ipAddress, quint16 port, int unitId)
{
    if (!m_modbusClient) {
        emit errorOccurred("Modbus客户端未初始化");
        return false;
    }

    // 如果已经连接，先断开
    if (m_modbusClient->state() != QModbusDevice::UnconnectedState) {
        qDebug() << "断开现有连接...";
        disconnectFromPlc();
        // 等待断开完成
        QEventLoop loop;
        QTimer::singleShot(500, &loop, &QEventLoop::quit);
        loop.exec();
    }

    qDebug() << "准备连接到PLC - IP:" << ipAddress << "端口:" << port << "Unit ID:" << unitId;

    // 设置连接参数（确保参数类型正确）
    m_modbusClient->setConnectionParameter(QModbusDevice::NetworkAddressParameter, QVariant(ipAddress));
    m_modbusClient->setConnectionParameter(QModbusDevice::NetworkPortParameter, QVariant(port));
    m_currentUnitId = unitId;
    
    // 验证参数设置
    QVariant addressParam = m_modbusClient->connectionParameter(QModbusDevice::NetworkAddressParameter);
    QVariant portParam = m_modbusClient->connectionParameter(QModbusDevice::NetworkPortParameter);
    qDebug() << "验证连接参数 - IP:" << addressParam.toString() << "端口:" << portParam.toInt();

    // 设置超时时间（毫秒）- 增加到10秒
    m_modbusClient->setTimeout(10000);
    m_modbusClient->setNumberOfRetries(1);  // 减少重试次数，避免等待时间过长

    // 连接到设备
    if (!m_modbusClient->connectDevice()) {
        QString errorMsg = QString("连接失败: %1").arg(m_modbusClient->errorString());
        qDebug() << errorMsg;
        emit errorOccurred(errorMsg);
        return false;
    }

    qDebug() << "连接请求已发送，等待连接完成...";
    return true;
}

void ModbusTcpClient::disconnectFromPlc()
{
    if (m_modbusClient && m_modbusClient->state() != QModbusDevice::UnconnectedState) {
        m_modbusClient->disconnectDevice();
    }
}

bool ModbusTcpClient::isConnected() const
{
    return m_modbusClient && 
           (m_modbusClient->state() == QModbusDevice::ConnectedState);
}

QString ModbusTcpClient::getConnectionStateString() const
{
    if (!m_modbusClient) {
        return "未初始化";
    }

    switch (m_modbusClient->state()) {
    case QModbusDevice::UnconnectedState:
        return "未连接";
    case QModbusDevice::ConnectingState:
        return "连接中...";
    case QModbusDevice::ConnectedState:
        return "已连接";
    case QModbusDevice::ClosingState:
        return "断开中...";
    default:
        return "未知状态";
    }
}

// ==================== 线圈操作（M区）====================

bool ModbusTcpClient::readCoil(quint16 address)
{
    if (!isConnected()) {
        emit errorOccurred("未连接到PLC");
        return false;
    }

    QModbusDataUnit readUnit(QModbusDataUnit::Coils, address, 1);
    QModbusReply* reply = m_modbusClient->sendReadRequest(readUnit, m_currentUnitId);
    
    if (!reply) {
        emit errorOccurred("读取请求发送失败");
        return false;
    }

    if (!reply->isFinished()) {
        RequestInfo info;
        info.type = RequestType::ReadCoil;
        info.address = address;
        info.count = 1;
        m_pendingRequests[reply] = info;
        connect(reply, &QModbusReply::finished, this, &ModbusTcpClient::onReadReady);
    } else {
        delete reply;
    }

    return true;
}

bool ModbusTcpClient::readCoils(quint16 startAddress, quint16 count)
{
    if (!isConnected()) {
        emit errorOccurred("未连接到PLC");
        return false;
    }

    QModbusDataUnit readUnit(QModbusDataUnit::Coils, startAddress, count);
    QModbusReply* reply = m_modbusClient->sendReadRequest(readUnit, m_currentUnitId);
    
    if (!reply) {
        emit errorOccurred("读取请求发送失败");
        return false;
    }

    if (!reply->isFinished()) {
        RequestInfo info;
        info.type = RequestType::ReadCoils;
        info.address = startAddress;
        info.count = count;
        m_pendingRequests[reply] = info;
        connect(reply, &QModbusReply::finished, this, &ModbusTcpClient::onReadReady);
    } else {
        delete reply;
    }

    return true;
}

bool ModbusTcpClient::writeCoil(quint16 address, bool value)
{
    if (!isConnected()) {
        emit errorOccurred("未连接到PLC");
        return false;
    }

    QModbusDataUnit writeUnit(QModbusDataUnit::Coils, address, 1);
    writeUnit.setValue(0, value ? 0xFF00 : 0x0000);

    QModbusReply* reply = m_modbusClient->sendWriteRequest(writeUnit, m_currentUnitId);
    
    if (!reply) {
        emit errorOccurred("写入请求发送失败");
        return false;
    }

    if (!reply->isFinished()) {
        RequestInfo info;
        info.type = RequestType::WriteCoil;
        info.address = address;
        info.count = 1;
        m_pendingRequests[reply] = info;
        connect(reply, &QModbusReply::finished, this, &ModbusTcpClient::onWriteReady);
    } else {
        delete reply;
    }

    return true;
}

// ==================== 保持寄存器操作（D区）====================

bool ModbusTcpClient::readHoldingRegisterInt(quint16 address)
{
    if (!isConnected()) {
        emit errorOccurred("未连接到PLC");
        return false;
    }

    QModbusDataUnit readUnit(QModbusDataUnit::HoldingRegisters, address, 1);
    QModbusReply* reply = m_modbusClient->sendReadRequest(readUnit, m_currentUnitId);
    
    if (!reply) {
        emit errorOccurred("读取请求发送失败");
        return false;
    }

    if (!reply->isFinished()) {
        RequestInfo info;
        info.type = RequestType::ReadHoldingRegisterInt;
        info.address = address;
        info.count = 1;
        m_pendingRequests[reply] = info;
        connect(reply, &QModbusReply::finished, this, &ModbusTcpClient::onReadReady);
    } else {
        delete reply;
    }

    return true;
}

bool ModbusTcpClient::readHoldingRegisterDInt(quint16 address)
{
    if (!isConnected()) {
        emit errorOccurred("未连接到PLC");
        return false;
    }

    QModbusDataUnit readUnit(QModbusDataUnit::HoldingRegisters, address, 2);
    QModbusReply* reply = m_modbusClient->sendReadRequest(readUnit, m_currentUnitId);
    
    if (!reply) {
        emit errorOccurred("读取请求发送失败");
        return false;
    }

    if (!reply->isFinished()) {
        RequestInfo info;
        info.type = RequestType::ReadHoldingRegisterDInt;
        info.address = address;
        info.count = 2;
        m_pendingRequests[reply] = info;
        connect(reply, &QModbusReply::finished, this, &ModbusTcpClient::onReadReady);
    } else {
        delete reply;
    }

    return true;
}

bool ModbusTcpClient::readHoldingRegisterReal(quint16 address)
{
    if (!isConnected()) {
        emit errorOccurred("未连接到PLC");
        return false;
    }

    QModbusDataUnit readUnit(QModbusDataUnit::HoldingRegisters, address, 2);
    QModbusReply* reply = m_modbusClient->sendReadRequest(readUnit, m_currentUnitId);
    
    if (!reply) {
        emit errorOccurred("读取请求发送失败");
        return false;
    }

    if (!reply->isFinished()) {
        RequestInfo info;
        info.type = RequestType::ReadHoldingRegisterReal;
        info.address = address;
        info.count = 2;
        m_pendingRequests[reply] = info;
        connect(reply, &QModbusReply::finished, this, &ModbusTcpClient::onReadReady);
    } else {
        delete reply;
    }

    return true;
}

bool ModbusTcpClient::readHoldingRegisters(quint16 startAddress, quint16 count)
{
    if (!isConnected()) {
        emit errorOccurred("未连接到PLC");
        return false;
    }

    QModbusDataUnit readUnit(QModbusDataUnit::HoldingRegisters, startAddress, count);
    QModbusReply* reply = m_modbusClient->sendReadRequest(readUnit, m_currentUnitId);
    
    if (!reply) {
        emit errorOccurred("读取请求发送失败");
        return false;
    }

    if (!reply->isFinished()) {
        RequestInfo info;
        info.type = RequestType::ReadHoldingRegisters;
        info.address = startAddress;
        info.count = count;
        m_pendingRequests[reply] = info;
        connect(reply, &QModbusReply::finished, this, &ModbusTcpClient::onReadReady);
    } else {
        delete reply;
    }

    return true;
}

bool ModbusTcpClient::writeHoldingRegisterInt(quint16 address, qint16 value)
{
    if (!isConnected()) {
        emit errorOccurred("未连接到PLC");
        return false;
    }

    QModbusDataUnit writeUnit(QModbusDataUnit::HoldingRegisters, address, 1);
    writeUnit.setValue(0, static_cast<quint16>(value));

    QModbusReply* reply = m_modbusClient->sendWriteRequest(writeUnit, m_currentUnitId);
    
    if (!reply) {
        emit errorOccurred("写入请求发送失败");
        return false;
    }

    if (!reply->isFinished()) {
        RequestInfo info;
        info.type = RequestType::WriteHoldingRegisterInt;
        info.address = address;
        info.count = 1;
        m_pendingRequests[reply] = info;
        connect(reply, &QModbusReply::finished, this, &ModbusTcpClient::onWriteReady);
    } else {
        delete reply;
    }

    return true;
}

bool ModbusTcpClient::writeHoldingRegisterDInt(quint16 address, qint32 value)
{
    if (!isConnected()) {
        emit errorOccurred("未连接到PLC");
        return false;
    }

    QVector<quint16> registers = dIntToRegisters(value);
    QModbusDataUnit writeUnit(QModbusDataUnit::HoldingRegisters, address, 2);
    writeUnit.setValue(0, registers[0]);
    writeUnit.setValue(1, registers[1]);

    QModbusReply* reply = m_modbusClient->sendWriteRequest(writeUnit, m_currentUnitId);
    
    if (!reply) {
        emit errorOccurred("写入请求发送失败");
        return false;
    }

    if (!reply->isFinished()) {
        RequestInfo info;
        info.type = RequestType::WriteHoldingRegisterDInt;
        info.address = address;
        info.count = 2;
        m_pendingRequests[reply] = info;
        connect(reply, &QModbusReply::finished, this, &ModbusTcpClient::onWriteReady);
    } else {
        delete reply;
    }

    return true;
}

bool ModbusTcpClient::writeHoldingRegisterReal(quint16 address, float value)
{
    if (!isConnected()) {
        emit errorOccurred("未连接到PLC");
        return false;
    }

    QVector<quint16> registers = realToRegisters(value);
    QModbusDataUnit writeUnit(QModbusDataUnit::HoldingRegisters, address, 2);
    writeUnit.setValue(0, registers[0]);
    writeUnit.setValue(1, registers[1]);

    QModbusReply* reply = m_modbusClient->sendWriteRequest(writeUnit, m_currentUnitId);
    
    if (!reply) {
        emit errorOccurred("写入请求发送失败");
        return false;
    }

    if (!reply->isFinished()) {
        RequestInfo info;
        info.type = RequestType::WriteHoldingRegisterReal;
        info.address = address;
        info.count = 2;
        m_pendingRequests[reply] = info;
        connect(reply, &QModbusReply::finished, this, &ModbusTcpClient::onWriteReady);
    } else {
        delete reply;
    }

    return true;
}

bool ModbusTcpClient::writeHoldingRegisters(quint16 startAddress, const QVector<quint16>& values)
{
    if (!isConnected()) {
        emit errorOccurred("未连接到PLC");
        return false;
    }

    QModbusDataUnit writeUnit(QModbusDataUnit::HoldingRegisters, startAddress, values.size());
    for (int i = 0; i < values.size(); ++i) {
        writeUnit.setValue(i, values[i]);
    }

    QModbusReply* reply = m_modbusClient->sendWriteRequest(writeUnit, m_currentUnitId);
    
    if (!reply) {
        emit errorOccurred("写入请求发送失败");
        return false;
    }

    if (!reply->isFinished()) {
        RequestInfo info;
        info.type = RequestType::WriteHoldingRegisters;
        info.address = startAddress;
        info.count = values.size();
        m_pendingRequests[reply] = info;
        connect(reply, &QModbusReply::finished, this, &ModbusTcpClient::onWriteReady);
    } else {
        delete reply;
    }

    return true;
}

// ==================== 私有槽函数 ====================

void ModbusTcpClient::onStateChanged(QModbusDevice::State state)
{
    bool connected = (state == QModbusDevice::ConnectedState);
    emit connectionStateChanged(connected);
    
    qDebug() << "Modbus连接状态变化:" << getConnectionStateString() 
             << "错误:" << m_modbusClient->errorString();
    
    // 不在这里发送错误信号，让onErrorOccurred统一处理
    // 这样可以避免在连接过程中（ConnectingState）误报错误
}

void ModbusTcpClient::onErrorOccurred(QModbusDevice::Error error)
{
    if (error != QModbusDevice::NoError) {
        QString errorMsg = QString("Modbus错误: %1").arg(m_modbusClient->errorString());
        QModbusDevice::State currentState = m_modbusClient->state();
        
        qDebug() << errorMsg << "错误代码:" << error << "当前状态:" << getConnectionStateString();
        
        // 只有在未连接状态或关闭状态时才发送错误信号
        // 这样可以避免在连接过程中（ConnectingState）误报错误
        if (currentState == QModbusDevice::UnconnectedState || 
            currentState == QModbusDevice::ClosingState) {
            // 如果是连接相关的错误，发送错误信号
            if (error == QModbusDevice::ConnectionError || 
                error == QModbusDevice::TimeoutError ||
                error == QModbusDevice::ProtocolError) {
                emit errorOccurred(errorMsg);
            }
        }
        // 如果是在连接中或已连接状态，只记录日志，不发送错误信号
        // 因为可能是临时错误，不影响最终连接结果
    }
}

void ModbusTcpClient::onReadReady()
{
    QModbusReply* reply = qobject_cast<QModbusReply*>(sender());
    if (!reply) {
        return;
    }

    if (!m_pendingRequests.contains(reply)) {
        reply->deleteLater();
        return;
    }

    RequestInfo info = m_pendingRequests.take(reply);

    if (reply->error() == QModbusDevice::NoError) {
        const QModbusDataUnit unit = reply->result();
        qDebug() << "读取成功 - 类型:" << static_cast<int>(info.type) 
                 << "地址:" << info.address << "寄存器数量:" << unit.valueCount();
        
        switch (info.type) {
        case RequestType::ReadCoil: {
            if (unit.valueCount() >= 1) {
                bool value = unit.value(0) != 0;
                emit coilReadCompleted(info.address, value);
            }
            break;
        }
        case RequestType::ReadCoils: {
            QVector<bool> values;
            for (int i = 0; i < unit.valueCount(); ++i) {
                values.append(unit.value(i) != 0);
            }
            emit coilsReadCompleted(info.address, values);
            break;
        }
        case RequestType::ReadHoldingRegisterInt: {
            if (unit.valueCount() >= 1) {
                qint16 value = static_cast<qint16>(unit.value(0));
                emit holdingRegisterIntReadCompleted(info.address, value);
            }
            break;
        }
        case RequestType::ReadHoldingRegisterDInt: {
            if (unit.valueCount() >= 2) {
                QVector<quint16> registers;
                registers.append(unit.value(0));
                registers.append(unit.value(1));
                qint32 value = registersToDInt(registers);
                emit holdingRegisterDIntReadCompleted(info.address, value);
            }
            break;
        }
        case RequestType::ReadHoldingRegisterReal: {
            if (unit.valueCount() >= 2) {
                QVector<quint16> registers;
                registers.append(unit.value(0));
                registers.append(unit.value(1));
                
                float value;
                
                // 如果第二个寄存器为0，说明可能是整数存储，直接使用第一个寄存器
                if (registers[1] == 0) {
                    // 直接使用第一个寄存器作为浮点数
                    value = static_cast<float>(registers[0]);
                    qDebug() << "读取REAL(整数模式) - 地址:" << info.address 
                             << "寄存器值:" << registers[0] << registers[1] 
                             << "直接使用:" << value;
                } else {
                    // 第二个寄存器不为0，尝试浮点数转换
                    value = registersToReal(registers);
                    qDebug() << "读取REAL(浮点模式) - 地址:" << info.address 
                             << "寄存器值:" << registers[0] << registers[1] 
                             << "转换后值:" << value;
                }
                
                emit holdingRegisterRealReadCompleted(info.address, value);
            } else {
                qDebug() << "读取REAL失败 - 地址:" << info.address << "寄存器数量不足:" << unit.valueCount();
            }
            break;
        }
        case RequestType::ReadHoldingRegisters: {
            QVector<quint16> values;
            for (int i = 0; i < unit.valueCount(); ++i) {
                values.append(unit.value(i));
            }
            emit holdingRegistersReadCompleted(info.address, values);
            break;
        }
        default:
            break;
        }
    } else {
        QString errorMsg = QString("读取失败: %1").arg(reply->errorString());
        qDebug() << "读取错误 - 地址:" << info.address 
                 << "类型:" << static_cast<int>(info.type)
                 << "错误:" << errorMsg << "错误代码:" << reply->error();
        emit errorOccurred(errorMsg);
    }

    reply->deleteLater();
}

void ModbusTcpClient::onWriteReady()
{
    QModbusReply* reply = qobject_cast<QModbusReply*>(sender());
    if (!reply) {
        return;
    }

    if (!m_pendingRequests.contains(reply)) {
        reply->deleteLater();
        return;
    }

    RequestInfo info = m_pendingRequests.take(reply);

    if (reply->error() == QModbusDevice::NoError) {
        switch (info.type) {
        case RequestType::WriteCoil:
            emit coilWriteCompleted(info.address, true);
            break;
        case RequestType::WriteHoldingRegisterInt:
        case RequestType::WriteHoldingRegisterDInt:
        case RequestType::WriteHoldingRegisterReal:
        case RequestType::WriteHoldingRegisters:
            emit holdingRegisterWriteCompleted(info.address, true);
            break;
        default:
            break;
        }
    } else {
        QString errorMsg = QString("写入失败: %1").arg(reply->errorString());
        emit errorOccurred(errorMsg);
        
        switch (info.type) {
        case RequestType::WriteCoil:
            emit coilWriteCompleted(info.address, false);
            break;
        case RequestType::WriteHoldingRegisterInt:
        case RequestType::WriteHoldingRegisterDInt:
        case RequestType::WriteHoldingRegisterReal:
        case RequestType::WriteHoldingRegisters:
            emit holdingRegisterWriteCompleted(info.address, false);
            break;
        default:
            break;
        }
    }

    reply->deleteLater();
}

// ==================== 私有辅助函数 ====================

QVector<quint16> ModbusTcpClient::dIntToRegisters(qint32 value)
{
    QVector<quint16> registers(2);
    // 小端序：低16位在前
    registers[0] = static_cast<quint16>(value & 0xFFFF);
    registers[1] = static_cast<quint16>((value >> 16) & 0xFFFF);
    return registers;
}

qint32 ModbusTcpClient::registersToDInt(const QVector<quint16>& registers)
{
    if (registers.size() < 2) {
        return 0;
    }
    // 小端序：低16位在前
    qint32 value = static_cast<qint32>(registers[0]) | 
                   (static_cast<qint32>(registers[1]) << 16);
    return value;
}

QVector<quint16> ModbusTcpClient::realToRegisters(float value)
{
    QVector<quint16> registers(2);
    // 将float的4个字节转换为2个16位寄存器（小端序）
    union {
        float f;
        quint32 i;
    } converter;
    converter.f = value;
    
    // 小端序：低16位在前
    registers[0] = static_cast<quint16>(converter.i & 0xFFFF);
    registers[1] = static_cast<quint16>((converter.i >> 16) & 0xFFFF);
    
    return registers;
}

float ModbusTcpClient::registersToReal(const QVector<quint16>& registers)
{
    if (registers.size() < 2) {
        return 0.0f;
    }
    
    // Modbus中REAL类型通常使用大端序（ABCD格式）：
    // 寄存器[0] = 高16位，寄存器[1] = 低16位
    // 但每个寄存器内部可能是小端序或大端序
    
    // 方法1：尝试标准Modbus大端序（ABCD）- 寄存器[0]是高16位，寄存器[1]是低16位
    union {
        float f;
        quint32 i;
        quint8 bytes[4];
    } converter1;
    
    // 大端序：高字节在前
    converter1.bytes[0] = (registers[0] >> 8) & 0xFF;  // 寄存器[0]的高字节
    converter1.bytes[1] = registers[0] & 0xFF;           // 寄存器[0]的低字节
    converter1.bytes[2] = (registers[1] >> 8) & 0xFF;  // 寄存器[1]的高字节
    converter1.bytes[3] = registers[1] & 0xFF;           // 寄存器[1]的低字节
    
    float result1 = converter1.f;
    qDebug() << "REAL转换尝试1(ABCD) - 寄存器[" << registers[0] << "," << registers[1] 
             << "] 字节[" << QString::number(converter1.bytes[0], 16) 
             << QString::number(converter1.bytes[1], 16)
             << QString::number(converter1.bytes[2], 16)
             << QString::number(converter1.bytes[3], 16)
             << "] -> " << result1;
    
    // 如果结果合理（不是0、NaN或极小值），返回它
    if (result1 != 0.0f && result1 == result1 && (result1 > 1e-6 || result1 < -1e-6)) {
        return result1;
    }
    
    // 方法2：尝试小端序（CDAB）- 寄存器[0]是低16位，寄存器[1]是高16位
    converter1.bytes[0] = registers[0] & 0xFF;           // 寄存器[0]的低字节
    converter1.bytes[1] = (registers[0] >> 8) & 0xFF;  // 寄存器[0]的高字节
    converter1.bytes[2] = registers[1] & 0xFF;           // 寄存器[1]的低字节
    converter1.bytes[3] = (registers[1] >> 8) & 0xFF;  // 寄存器[1]的高字节
    
    float result2 = converter1.f;
    qDebug() << "REAL转换尝试2(CDAB) - 寄存器[" << registers[0] << "," << registers[1] 
             << "] -> " << result2;
    
    if (result2 != 0.0f && result2 == result2 && (result2 > 1e-6 || result2 < -1e-6)) {
        return result2;
    }
    
    // 方法3：尝试BADC格式（寄存器内部字节交换）
    converter1.bytes[0] = registers[0] & 0xFF;
    converter1.bytes[1] = (registers[0] >> 8) & 0xFF;
    converter1.bytes[2] = registers[1] & 0xFF;
    converter1.bytes[3] = (registers[1] >> 8) & 0xFF;
    
    float result3 = converter1.f;
    qDebug() << "REAL转换尝试3(BADC) - 寄存器[" << registers[0] << "," << registers[1] 
             << "] -> " << result3;
    
    if (result3 != 0.0f && result3 == result3 && (result3 > 1e-6 || result3 < -1e-6)) {
        return result3;
    }
    
    // 如果都不合理，返回第一个结果（即使可能是0）
    qDebug() << "REAL转换 - 所有尝试都不合理，返回第一个结果:" << result1;
    return result1;
}

