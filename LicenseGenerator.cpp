/**
 * @file LicenseGenerator.cpp
 * @brief 注册码生成工具（独立控制台程序）
 * @details 用于根据设备序列号生成注册码
 * 
 * 使用方法：
 * 1. 编译此文件为独立可执行文件
 * 2. 运行: LicenseGenerator.exe <设备序列号>
 * 3. 输出注册码
 */

#include "DeviceLock.h"
#include <QCoreApplication>
#include <QDebug>
#include <iostream>
#include <QTextStream>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    
    QTextStream out(stdout);
    QTextStream err(stderr);
    
    if (argc < 2) {
        err << "错误：缺少参数" << Qt::endl;
        out << "用法: LicenseGenerator.exe <设备序列号>" << Qt::endl;
        out << "示例: LicenseGenerator.exe \"BFEBFBFF000906E9-1234567890ABCDEF\"" << Qt::endl;
        return 1;
    }
    
    QString deviceSerial = QString::fromLocal8Bit(argv[1]);
    
    if (deviceSerial.isEmpty()) {
        err << "错误：设备序列号不能为空" << Qt::endl;
        return 1;
    }
    
    // 生成注册码
    QString licenseKey = DeviceLock::generateLicenseKey(deviceSerial);
    
    if (licenseKey.isEmpty()) {
        err << "错误：注册码生成失败" << Qt::endl;
        return 1;
    }
    
    // 输出结果
    out << "========================================" << Qt::endl;
    out << "  注册码生成工具" << Qt::endl;
    out << "========================================" << Qt::endl;
    out << "设备序列号: " << deviceSerial << Qt::endl;
    out << "注册码:     " << licenseKey << Qt::endl;
    out << "========================================" << Qt::endl;
    
    return 0;
}

