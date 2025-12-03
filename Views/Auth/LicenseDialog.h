#pragma once

#include <QDialog>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QCloseEvent>
#include "Models/Auth/DeviceLock.h"

/**
 * @brief 软件授权验证对话框
 * @details 全屏显示，不能退出，样式与主界面一致
 */
class LicenseDialog : public QDialog
{
    Q_OBJECT

public:
    explicit LicenseDialog(QWidget* parent = nullptr);
    ~LicenseDialog() = default;

    /**
     * @brief 检查是否已授权（静态方法，供外部调用）
     * @return true=已授权，false=需要输入注册码
     */
    static bool checkLicense();

signals:
    /**
     * @brief 授权验证成功信号
     */
    void licenseVerified();

private slots:
    void onRegisterClicked();
    void onSaveDeviceSerial();
    void onCopyLicenseKey();

private:
    void setupUI();
    void initStyle();
    void closeEvent(QCloseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    QString findUsbDrive();

    DeviceLock* m_deviceLock;
    
    // UI组件
    QLabel* m_titleLabel;
    QLabel* m_deviceSerialLabel;
    QLineEdit* m_deviceSerialEdit;
    QPushButton* m_saveBtn;
    QLineEdit* m_licenseEdit;
    QPushButton* m_copyLicenseBtn;
    QPushButton* m_registerBtn;
    QLabel* m_statusLabel;
};

