#include "DeviceLock.h"
#include <QCryptographicHash>
#include <QDebug>

#ifdef Q_OS_WIN
#include <windows.h>
#include <intrin.h>
#include <comdef.h>
#include <Wbemidl.h>
#pragma comment(lib, "wbemuuid.lib")
#pragma comment(lib, "comsuppw.lib")
#endif

// 注册表路径：HKEY_CURRENT_USER\Software\PharmQCS\License
const QString DeviceLock::REGISTRY_KEY_PATH = "Software\\PharmQCS\\License";
const QString DeviceLock::REGISTRY_VALUE_NAME = "LicenseKey";

DeviceLock::DeviceLock()
{
}

QString DeviceLock::getDeviceSerial()
{
    QString cpuSerial = getCpuSerial();
    QString hddSerial = getHardDiskSerial();
    
    // 组合CPU和硬盘序列号
    QString deviceSerial = cpuSerial + "-" + hddSerial;
    
    qDebug() << "CPU Serial:" << cpuSerial;
    qDebug() << "HDD Serial:" << hddSerial;
    qDebug() << "Device Serial:" << deviceSerial;
    
    return deviceSerial;
}

QString DeviceLock::generateLicenseKey(const QString& deviceSerial)
{
    try {
        // 使用MD5算法对设备序列号进行哈希
        QByteArray data = QCryptographicHash::hash(deviceSerial.toUtf8(), QCryptographicHash::Md5);
        QString md5 = data.toHex().toUpper();
        
        // 分割MD5字符串并添加固定前缀和后缀
        // 格式：5 + MD5前10位 + 1 + MD5后22位 + 2
        QString str1 = md5.mid(0, 10);   // 前10位
        QString str2 = md5.mid(10);      // 后22位
        QString licenseKey = "5" + str1 + "1" + str2 + "2";
        
        return licenseKey;
    }
    catch (...) {
        qDebug() << "Error generating license key";
        return QString();
    }
}

bool DeviceLock::validateLicense(const QString& licenseKey)
{
    QString deviceSerial = getDeviceSerial();
    QString expectedKey = generateLicenseKey(deviceSerial);
    
    return (licenseKey == expectedKey);
}

QString DeviceLock::getCpuSerial()
{
#ifdef Q_OS_WIN
    // 方法1：使用WMI获取CPU序列号（更可靠）
    HRESULT hres;
    
    // 初始化COM
    hres = CoInitializeEx(0, COINIT_MULTITHREADED);
    bool comInitialized = SUCCEEDED(hres);
    // 如果 COM 已经初始化（RPC_E_CHANGED_MODE 或 S_FALSE），继续执行
    if (FAILED(hres) && hres != RPC_E_CHANGED_MODE) {
        qDebug() << "Failed to initialize COM library";
        return "UNKNOWN-CPU";
    }
    
    // 初始化COM安全
    hres = CoInitializeSecurity(NULL, -1, NULL, NULL, RPC_C_AUTHN_LEVEL_NONE,
                                RPC_C_IMP_LEVEL_IMPERSONATE, NULL, EOAC_NONE, NULL);
    
    // 获取WMI连接
    IWbemLocator* pLoc = NULL;
    hres = CoCreateInstance(CLSID_WbemLocator, 0, CLSCTX_INPROC_SERVER,
                            IID_IWbemLocator, (LPVOID*)&pLoc);
    
    if (FAILED(hres)) {
        if (comInitialized) CoUninitialize();
        qDebug() << "Failed to create IWbemLocator object";
        return "UNKNOWN-CPU";
    }
    
    IWbemServices* pSvc = NULL;
    hres = pLoc->ConnectServer(_bstr_t(L"ROOT\\CIMV2"), NULL, NULL, 0, NULL, 0, 0, &pSvc);
    
    if (FAILED(hres)) {
        pLoc->Release();
        if (comInitialized) CoUninitialize();
        qDebug() << "Failed to connect to WMI";
        return "UNKNOWN-CPU";
    }
    
    // 设置安全级别
    hres = CoSetProxyBlanket(pSvc, RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE, NULL,
                              RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE, NULL, EOAC_NONE);
    
    if (FAILED(hres)) {
        pSvc->Release();
        pLoc->Release();
        if (comInitialized) CoUninitialize();
        qDebug() << "Failed to set proxy blanket";
        return "UNKNOWN-CPU";
    }
    
    // 执行查询
    IEnumWbemClassObject* pEnumerator = NULL;
    hres = pSvc->ExecQuery(bstr_t("WQL"),
                           bstr_t("SELECT ProcessorId FROM Win32_Processor"),
                           WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATELY, NULL, &pEnumerator);
    
    if (FAILED(hres)) {
        pSvc->Release();
        pLoc->Release();
        if (comInitialized) CoUninitialize();
        qDebug() << "Failed to execute WQL query";
        return "UNKNOWN-CPU";
    }
    
    // 获取结果
    IWbemClassObject* pclsObj = NULL;
    ULONG uReturn = 0;
    QString cpuSerial = "UNKNOWN-CPU";
    
    while (pEnumerator) {
        HRESULT hr = pEnumerator->Next(WBEM_INFINITE, 1, &pclsObj, &uReturn);
        if (0 == uReturn) break;
        
        VARIANT vtProp;
        hr = pclsObj->Get(L"ProcessorId", 0, &vtProp, 0, 0);
        if (SUCCEEDED(hr)) {
            cpuSerial = QString::fromWCharArray(vtProp.bstrVal);
            VariantClear(&vtProp);
        }
        pclsObj->Release();
    }
    
    // 清理
    pSvc->Release();
    pLoc->Release();
    pEnumerator->Release();
    if (comInitialized) {
        CoUninitialize();
    }
    
    return cpuSerial;
#else
    return "UNKNOWN-CPU";
#endif
}

QString DeviceLock::getHardDiskSerial()
{
#ifdef Q_OS_WIN
    // 使用WMI获取硬盘序列号
    HRESULT hres;
    
    // 初始化COM
    hres = CoInitializeEx(0, COINIT_MULTITHREADED);
    bool comInitialized = SUCCEEDED(hres);
    // 如果 COM 已经初始化（RPC_E_CHANGED_MODE 或 S_FALSE），继续执行
    if (FAILED(hres) && hres != RPC_E_CHANGED_MODE) {
        return "UNKNOWN-HDD";
    }
    
    hres = CoInitializeSecurity(NULL, -1, NULL, NULL, RPC_C_AUTHN_LEVEL_NONE,
                                RPC_C_IMP_LEVEL_IMPERSONATE, NULL, EOAC_NONE, NULL);
    
    IWbemLocator* pLoc = NULL;
    hres = CoCreateInstance(CLSID_WbemLocator, 0, CLSCTX_INPROC_SERVER,
                            IID_IWbemLocator, (LPVOID*)&pLoc);
    
    if (FAILED(hres)) {
        if (comInitialized) CoUninitialize();
        return "UNKNOWN-HDD";
    }
    
    IWbemServices* pSvc = NULL;
    hres = pLoc->ConnectServer(_bstr_t(L"ROOT\\CIMV2"), NULL, NULL, 0, NULL, 0, 0, &pSvc);
    
    if (FAILED(hres)) {
        pLoc->Release();
        if (comInitialized) CoUninitialize();
        return "UNKNOWN-HDD";
    }
    
    hres = CoSetProxyBlanket(pSvc, RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE, NULL,
                              RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE, NULL, EOAC_NONE);
    
    if (FAILED(hres)) {
        pSvc->Release();
        pLoc->Release();
        if (comInitialized) CoUninitialize();
        return "UNKNOWN-HDD";
    }
    
    // 查询物理磁盘序列号（通常取第一个）
    IEnumWbemClassObject* pEnumerator = NULL;
    hres = pSvc->ExecQuery(bstr_t("WQL"),
                           bstr_t("SELECT SerialNumber FROM Win32_PhysicalMedia WHERE Tag='\\\\\\\\.\\\\PHYSICALDRIVE0'"),
                           WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATELY, NULL, &pEnumerator);
    
    QString hddSerial = "UNKNOWN-HDD";
    
    if (SUCCEEDED(hres)) {
        IWbemClassObject* pclsObj = NULL;
        ULONG uReturn = 0;
        
        while (pEnumerator) {
            HRESULT hr = pEnumerator->Next(WBEM_INFINITE, 1, &pclsObj, &uReturn);
            if (0 == uReturn) break;
            
            VARIANT vtProp;
            hr = pclsObj->Get(L"SerialNumber", 0, &vtProp, 0, 0);
            if (SUCCEEDED(hr) && vtProp.vt == VT_BSTR) {
                // 清理序列号中的空格和特殊字符
                QString serial = QString::fromWCharArray(vtProp.bstrVal).trimmed();
                serial = serial.replace(" ", "").replace("-", "");
                if (!serial.isEmpty()) {
                    hddSerial = serial;
                }
                VariantClear(&vtProp);
            }
            pclsObj->Release();
        }
        pEnumerator->Release();
    }
    
    // 如果上面的方法失败，尝试获取逻辑磁盘序列号
    if (hddSerial == "UNKNOWN-HDD") {
        pEnumerator = NULL;
        hres = pSvc->ExecQuery(bstr_t("WQL"),
                               bstr_t("SELECT VolumeSerialNumber FROM Win32_LogicalDisk WHERE DeviceID='C:'"),
                               WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATELY, NULL, &pEnumerator);
        
        if (SUCCEEDED(hres)) {
            IWbemClassObject* pclsObj = NULL;
            ULONG uReturn = 0;
            
            while (pEnumerator) {
                HRESULT hr = pEnumerator->Next(WBEM_INFINITE, 1, &pclsObj, &uReturn);
                if (0 == uReturn) break;
                
                VARIANT vtProp;
                hr = pclsObj->Get(L"VolumeSerialNumber", 0, &vtProp, 0, 0);
                if (SUCCEEDED(hr) && vtProp.vt == VT_BSTR) {
                    QString serial = QString::fromWCharArray(vtProp.bstrVal).trimmed();
                    if (!serial.isEmpty()) {
                        hddSerial = serial;
                    }
                    VariantClear(&vtProp);
                }
                pclsObj->Release();
            }
            pEnumerator->Release();
        }
    }
    
    pSvc->Release();
    pLoc->Release();
    if (comInitialized) {
        CoUninitialize();
    }
    
    return hddSerial;
#else
    return "UNKNOWN-HDD";
#endif
}

QString DeviceLock::loadLicenseFromRegistry()
{
#ifdef Q_OS_WIN
    HKEY hKey;
    LONG result = RegOpenKeyExA(HKEY_CURRENT_USER, REGISTRY_KEY_PATH.toStdString().c_str(),
                                 0, KEY_READ, &hKey);
    
    if (result != ERROR_SUCCESS) {
        return QString();
    }
    
    char buffer[512] = {0};
    DWORD bufferSize = sizeof(buffer);
    DWORD type = REG_SZ;
    
    result = RegQueryValueExA(hKey, REGISTRY_VALUE_NAME.toStdString().c_str(),
                              NULL, &type, (LPBYTE)buffer, &bufferSize);
    
    RegCloseKey(hKey);
    
    if (result == ERROR_SUCCESS) {
        return QString::fromLocal8Bit(buffer);
    }
#endif
    return QString();
}

bool DeviceLock::saveLicenseToRegistry(const QString& licenseKey)
{
#ifdef Q_OS_WIN
    HKEY hKey;
    LONG result = RegCreateKeyExA(HKEY_CURRENT_USER, REGISTRY_KEY_PATH.toStdString().c_str(),
                                   0, NULL, REG_OPTION_NON_VOLATILE,
                                   KEY_WRITE, NULL, &hKey, NULL);
    
    if (result != ERROR_SUCCESS) {
        qDebug() << "Failed to create/open registry key";
        return false;
    }
    
    QByteArray data = licenseKey.toLocal8Bit();
    result = RegSetValueExA(hKey, REGISTRY_VALUE_NAME.toStdString().c_str(),
                            0, REG_SZ, (const BYTE*)data.data(), data.size() + 1);
    
    RegCloseKey(hKey);
    
    if (result == ERROR_SUCCESS) {
        qDebug() << "License saved to registry successfully";
        return true;
    }
#endif
    return false;
}

bool DeviceLock::isRegistered()
{
    QString savedLicense = loadLicenseFromRegistry();
    if (savedLicense.isEmpty()) {
        return false;
    }
    
    return validateLicense(savedLicense);
}

