#pragma once

#include <QString>

/**
 * @brief 设备锁类 - 实现硬件绑定和注册码验证
 * @details 通过读取CPU和硬盘序列号生成设备码，使用MD5算法生成注册码
 */
class DeviceLock
{
public:
    DeviceLock();
    ~DeviceLock() = default;

    /**
     * @brief 获取设备序列号（机器码）
     * @return 设备序列号字符串
     */
    QString getDeviceSerial();

    /**
     * @brief 根据设备序列号生成注册码
     * @param deviceSerial 设备序列号
     * @return 注册码字符串
     * @details 算法：MD5(deviceSerial) -> 5 + 前10位 + 1 + 后22位 + 2
     */
    static QString generateLicenseKey(const QString& deviceSerial);

    /**
     * @brief 验证注册码是否有效
     * @param licenseKey 输入的注册码
     * @return true=有效，false=无效
     */
    bool validateLicense(const QString& licenseKey);

    /**
     * @brief 从注册表读取已保存的注册码
     * @return 注册码字符串，如果不存在则返回空字符串
     */
    QString loadLicenseFromRegistry();

    /**
     * @brief 将注册码保存到注册表
     * @param licenseKey 注册码
     * @return true=成功，false=失败
     */
    bool saveLicenseToRegistry(const QString& licenseKey);

    /**
     * @brief 检查是否已注册（从注册表读取并验证）
     * @return true=已注册且有效，false=未注册或无效
     */
    bool isRegistered();

private:
    /**
     * @brief 获取CPU序列号（Windows）
     * @return CPU序列号字符串
     */
    QString getCpuSerial();

    /**
     * @brief 获取硬盘序列号（Windows）
     * @return 硬盘序列号字符串
     */
    QString getHardDiskSerial();

    // 注册表路径
    static const QString REGISTRY_KEY_PATH;
    static const QString REGISTRY_VALUE_NAME;
};

