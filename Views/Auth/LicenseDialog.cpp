#include "LicenseDialog.h"
#include <QApplication>
#include <QClipboard>
#include <QMessageBox>
#include <QKeyEvent>
#include <QTimer>
#include <QDebug>
#include <QScreen>
#include <QGuiApplication>
#include <QFile>
#include <QTextStream>
#include <QDir>
#ifdef Q_OS_WIN
#include <windows.h>
#endif

LicenseDialog::LicenseDialog(QWidget* parent)
    : QDialog(parent)
    , m_deviceLock(new DeviceLock())
{
    // Set as fullscreen, frameless, always on top, and prevent closing
    // Use Qt::Window instead of Qt::Dialog to allow true fullscreen
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::CustomizeWindowHint);
    setWindowState(Qt::WindowFullScreen | Qt::WindowActive | Qt::WindowMaximized);
    setAttribute(Qt::WA_DeleteOnClose, false);
    
    // Get screen geometry and set window to cover entire screen
    QScreen* screen = QGuiApplication::primaryScreen();
    if (screen) {
        QRect screenGeometry = screen->geometry();
        setGeometry(screenGeometry);
    }
    
    setupUI();
    initStyle();
    
    // 获取并显示设备序列号
    QString deviceSerial = m_deviceLock->getDeviceSerial();
    m_deviceSerialEdit->setText(deviceSerial);
    m_deviceSerialEdit->setReadOnly(true);
    
    // Generate license key and print to console
    QString licenseKey = DeviceLock::generateLicenseKey(deviceSerial);
    qDebug().noquote() << "\n";
    qDebug().noquote() << "========================================";
    qDebug().noquote() << "  Device Serial (Machine Code)";
    qDebug().noquote() << "========================================";
    qDebug().noquote() << deviceSerial;
    qDebug().noquote() << "";
    qDebug().noquote() << "========================================";
    qDebug().noquote() << "  License Key";
    qDebug().noquote() << "========================================";
    qDebug().noquote() << licenseKey;
    qDebug().noquote() << "";
    qDebug().noquote() << "========================================";
    qDebug().noquote() << "Please enter the license key above";
    qDebug().noquote() << "========================================";
    qDebug().noquote() << "\n";
    
    // 连接信号槽
    connect(m_registerBtn, &QPushButton::clicked, this, &LicenseDialog::onRegisterClicked);
    connect(m_saveBtn, &QPushButton::clicked, this, &LicenseDialog::onSaveDeviceSerial);
    connect(m_copyLicenseBtn, &QPushButton::clicked, this, &LicenseDialog::onCopyLicenseKey);
}

bool LicenseDialog::checkLicense()
{
    DeviceLock deviceLock;
    return deviceLock.isRegistered();
}

void LicenseDialog::setupUI()
{
    // 主布局
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);
    
    // 顶部标题栏
    QWidget* headerWidget = new QWidget(this);
    headerWidget->setFixedHeight(60); // Match Login Header height
    headerWidget->setObjectName("LicenseHeader");
    
    QHBoxLayout* headerLayout = new QHBoxLayout(headerWidget);
    headerLayout->setContentsMargins(20, 0, 20, 0); // Match Login margins
    
    m_titleLabel = new QLabel("DITSYN TECHNOLOGY - 软件授权", headerWidget);
    // Upper font: Inter-Bold
    m_titleLabel->setStyleSheet("color: white; font-family: 'Inter'; font-size: 18px; font-weight: bold;");
    headerLayout->addWidget(m_titleLabel);
    headerLayout->addStretch();
    
    mainLayout->addWidget(headerWidget);
    
    // 中间内容区
    QWidget* contentWidget = new QWidget(this);
    contentWidget->setObjectName("LicenseContent");
    
    QVBoxLayout* contentLayout = new QVBoxLayout(contentWidget);
    contentLayout->setContentsMargins(60, 40, 60, 40);
    contentLayout->setSpacing(20);

    // Add stretch to push content to center vertically
    contentLayout->addStretch();
    
    // Logo
    QLabel* logoLabel = new QLabel(contentWidget);
    QPixmap logoPixmap(":/image/logo_finish.png");
    if (!logoPixmap.isNull()) {
        logoLabel->setPixmap(logoPixmap.scaled(450, 450, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
    logoLabel->setAlignment(Qt::AlignCenter);
    contentLayout->addWidget(logoLabel);
    
    // 说明文字
    QLabel* infoLabel = new QLabel("请输入有效的授权码以继续使用本软件", contentWidget);
    infoLabel->setStyleSheet("color: #3A96A8; font-family: 'Inter'; font-size: 16px; font-weight: normal;");
    infoLabel->setAlignment(Qt::AlignCenter);
    contentLayout->addWidget(infoLabel);
    
    // 设备序列号区域
    QFrame* deviceFrame = new QFrame(contentWidget);
    deviceFrame->setObjectName("DeviceFrame");
    // Background handled in initStyle
    
    QVBoxLayout* deviceLayout = new QVBoxLayout(deviceFrame);
    deviceLayout->setSpacing(12);
    
    QLabel* deviceLabel = new QLabel("设备序列号（机器码）：", deviceFrame);
    deviceLabel->setStyleSheet("color: #3A96A8; font-family: 'Inter'; font-size: 15px; font-weight: bold;");
    
    QHBoxLayout* deviceInputLayout = new QHBoxLayout();
    deviceInputLayout->setSpacing(10);
    
    m_deviceSerialEdit = new QLineEdit(deviceFrame);
    m_deviceSerialEdit->setStyleSheet(
        "QLineEdit {"
        "    min-height: 45px;"
        "    border: 1px solid #E0E0E0;"
        "    border-radius: 6px;"
        "    padding: 6px 15px;"
        "    background-color: #F0F4F8;"
        "    font-family: 'Inter';"
        "    font-size: 14px;"
        "    color: #333;"
        "    font-weight: normal;"
        "}"
        "QLineEdit:focus {"
        "    border: 1px solid #3A96A8;"
        "    background-color: #FFFFFF;"
        "}"
    );
    
    m_saveBtn = new QPushButton("保存", deviceFrame);
    m_saveBtn->setFixedSize(100, 45);
    m_saveBtn->setCursor(Qt::PointingHandCursor);
    m_saveBtn->setStyleSheet(
        "QPushButton {"
        "    background-color: #3A96A8;"
        "    color: white;"
        "    border: none;"
        "    border-radius: 6px;"
        "    font-family: 'Inter';"
        "    font-size: 16px;"
        "    font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "    background-color: #4AAabD;"
        "}"
        "QPushButton:pressed {"
        "    background-color: #2F7F8F;"
        "}"
    );
    
    deviceInputLayout->addWidget(m_deviceSerialEdit);
    deviceInputLayout->addWidget(m_saveBtn);
    
    deviceLayout->addWidget(deviceLabel);
    deviceLayout->addLayout(deviceInputLayout);
    
    contentLayout->addWidget(deviceFrame);
    
    // 注册码输入区域
    QFrame* licenseFrame = new QFrame(contentWidget);
    licenseFrame->setObjectName("LicenseFrame");
    // Background handled in initStyle
    
    QVBoxLayout* licenseLayout = new QVBoxLayout(licenseFrame);
    licenseLayout->setSpacing(12);
    
    QLabel* licenseLabel = new QLabel("授权码：", licenseFrame);
    licenseLabel->setStyleSheet("color: #3A96A8; font-family: 'Inter'; font-size: 15px; font-weight: bold;");
    
    QHBoxLayout* licenseInputLayout = new QHBoxLayout();
    licenseInputLayout->setSpacing(10);
    
    m_licenseEdit = new QLineEdit(licenseFrame);
    m_licenseEdit->setPlaceholderText("请输入授权码");
    m_licenseEdit->setStyleSheet(
        "QLineEdit {"
        "    min-height: 45px;"
        "    border: 1px solid #E0E0E0;"
        "    border-radius: 6px;"
        "    padding: 6px 15px;"
        "    background-color: #F0F4F8;"
        "    font-family: 'Inter';"
        "    font-size: 14px;"
        "    color: #333;"
        "    font-weight: normal;"
        "}"
        "QLineEdit:focus {"
        "    border: 1px solid #3A96A8;"
        "    background-color: #FFFFFF;"
        "}"
    );
    
    m_copyLicenseBtn = new QPushButton("载入", licenseFrame);
    m_copyLicenseBtn->setFixedSize(100, 45);
    m_copyLicenseBtn->setCursor(Qt::PointingHandCursor);
    m_copyLicenseBtn->setStyleSheet(
        "QPushButton {"
        "    background-color: #3A96A8;"
        "    color: white;"
        "    border: none;"
        "    border-radius: 6px;"
        "    font-family: 'Inter';"
        "    font-size: 16px;"
        "    font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "    background-color: #4AAabD;"
        "}"
        "QPushButton:pressed {"
        "    background-color: #2F7F8F;"
        "}"
    );
    
    licenseInputLayout->addWidget(m_licenseEdit);
    licenseInputLayout->addWidget(m_copyLicenseBtn);
    
    // Register Button (Updated to match Login Button style)
    m_registerBtn = new QPushButton("注 册", licenseFrame);
    m_registerBtn->setFixedSize(200, 50);
    m_registerBtn->setCursor(Qt::PointingHandCursor);
    m_registerBtn->setStyleSheet(
        "QPushButton {"
        "    background-color: #3A96A8;" 
        "    color: white;"
        "    border: none;"
        "    border-radius: 6px;"
        "    font-family: 'Inter';"
        "    font-size: 16px;"
        "    font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "    background-color: #4AAabD;"
        "}"
        "QPushButton:pressed {"
        "    background-color: #2F7F8F;"
        "}"
    );
    
    licenseLayout->addWidget(licenseLabel);
    licenseLayout->addLayout(licenseInputLayout);
    licenseLayout->addSpacing(10);
    licenseLayout->addWidget(m_registerBtn, 0, Qt::AlignHCenter);
    
    contentLayout->addWidget(licenseFrame);
    
    // 状态标签
    m_statusLabel = new QLabel("", contentWidget);
    m_statusLabel->setStyleSheet("color: #FF4D4F; font-family: 'Inter'; font-size: 14px; font-weight: normal;");
    m_statusLabel->setAlignment(Qt::AlignCenter);
    m_statusLabel->setWordWrap(true);
    contentLayout->addWidget(m_statusLabel);
    
    contentLayout->addStretch();
    
    mainLayout->addWidget(contentWidget);
    
    // 底部状态栏
    QWidget* footerWidget = new QWidget(this);
    footerWidget->setFixedHeight(40);
    footerWidget->setObjectName("LicenseFooter");
    
    QHBoxLayout* footerLayout = new QHBoxLayout(footerWidget);
    footerLayout->setContentsMargins(20, 0, 20, 0);
    
    QLabel* footerLabel = new QLabel("© 2024 DITSYN TECHNOLOGY - 禁止未经授权使用", footerWidget);
    footerLabel->setStyleSheet("color: #FFFFFF; font-family: 'Inter'; font-size: 12px; font-weight: normal;");
    footerLayout->addWidget(footerLabel);
    
    mainLayout->addWidget(footerWidget);
}

void LicenseDialog::initStyle()
{
    QString qss = R"(
        QDialog {
            background-color: #DDEEFF; /* Light blueish background */
        }
        
        QWidget#LicenseHeader {
            background-color: #3A96A8;
            border: none;
        }
        
        QWidget#LicenseContent {
            background-color: #DDEEFF; /* Match dialog background */
        }
        
        QWidget#LicenseFooter {
            background-color: #3A96A8;
            border: none;
        }
        
        QFrame#DeviceFrame, QFrame#LicenseFrame {
            background-color: rgba(255, 255, 255, 0.4);
            border-radius: 8px;
            padding: 20px;
            border: none;
        }
    )";
    setStyleSheet(qss);
}

void LicenseDialog::onRegisterClicked()
{
    QString licenseKey = m_licenseEdit->text().trimmed();
    
    if (licenseKey.isEmpty()) {
        m_statusLabel->setText("错误：请输入授权码");
        m_statusLabel->setStyleSheet("color: #FF4D4F; font-size: 14px; font-weight: 500;");
        return;
    }
    
    // 验证注册码
    if (m_deviceLock->validateLicense(licenseKey)) {
        // 保存到注册表
        if (m_deviceLock->saveLicenseToRegistry(licenseKey)) {
            m_statusLabel->setText("✓ 注册成功！正在启动应用程序...");
            m_statusLabel->setStyleSheet("color: #52C41A; font-size: 14px; font-weight: 500;");
            
            // 延迟一下让用户看到成功消息
            QTimer::singleShot(1000, this, [this]() {
                emit licenseVerified();
                accept();
            });
        } else {
            m_statusLabel->setText("错误：保存授权码失败，请检查权限");
            m_statusLabel->setStyleSheet("color: #FF4D4F; font-size: 14px; font-weight: 500;");
        }
    } else {
        m_statusLabel->setText("错误：无效的授权码，请检查后重试");
        m_statusLabel->setStyleSheet("color: #FF4D4F; font-size: 14px; font-weight: 500;");
        m_licenseEdit->clear();
        m_licenseEdit->setFocus();
    }
}

QString LicenseDialog::findUsbDrive()
{
#ifdef Q_OS_WIN
    QList<QFileInfo> drives = QDir::drives();
    for (const QFileInfo& drive : drives) {
        QString drivePath = drive.absolutePath();
        QString rootPath = drivePath.left(2); // 例如 "C:"
        
        UINT driveType = GetDriveTypeA(rootPath.toLocal8Bit().constData());
        // DRIVE_REMOVABLE = 2 表示可移动驱动器（U盘）
        if (driveType == DRIVE_REMOVABLE) {
            return drivePath;
        }
    }
#endif
    return QString(); // 未找到U盘
}

void LicenseDialog::onSaveDeviceSerial()
{
    QString deviceSerial = m_deviceSerialEdit->text();
    QString usbPath = findUsbDrive();
    
    if (usbPath.isEmpty()) {
        m_statusLabel->setText("错误：未找到U盘，请插入U盘");
        m_statusLabel->setStyleSheet("color: #FF4D4F; font-size: 14px; font-weight: 500;");
        QTimer::singleShot(2000, this, [this]() {
            m_statusLabel->clear();
        });
        return;
    }
    
    QString filePath = usbPath + "machine_code.txt";
    
    QFile file(filePath);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&file);
        out << deviceSerial;
        file.close();
        
        m_statusLabel->setText("✓ 设备序列号已保存到U盘： " + filePath);
        m_statusLabel->setStyleSheet("color: #52C41A; font-size: 14px; font-weight: 500;");
    } else {
        m_statusLabel->setText("错误：保存文件失败，请检查权限");
        m_statusLabel->setStyleSheet("color: #FF4D4F; font-size: 14px; font-weight: 500;");
    }
    
    // 2秒后清除提示
    QTimer::singleShot(2000, this, [this]() {
        m_statusLabel->clear();
    });
}

void LicenseDialog::onCopyLicenseKey()
{
    QString usbPath = findUsbDrive();
    
    if (usbPath.isEmpty()) {
        m_statusLabel->setText("错误：未找到U盘，请插入U盘");
        m_statusLabel->setStyleSheet("color: #FF4D4F; font-size: 14px; font-weight: 500;");
        QTimer::singleShot(2000, this, [this]() {
            m_statusLabel->clear();
        });
        return;
    }
    
    QString filePath = usbPath + "license.txt";
    
    QFile file(filePath);
    if (file.exists() && file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        QString licenseKey = in.readAll().trimmed();
        file.close();
        
        if (licenseKey.isEmpty()) {
            m_statusLabel->setText("错误：授权码文件为空，请检查文件内容");
            m_statusLabel->setStyleSheet("color: #FF4D4F; font-size: 14px; font-weight: 500;");
        } else {
            m_licenseEdit->setText(licenseKey);
            m_statusLabel->setText("✓ 授权码已从U盘载入： " + filePath);
            m_statusLabel->setStyleSheet("color: #52C41A; font-size: 14px; font-weight: 500;");
        }
    } else {
        m_statusLabel->setText("错误：未找到授权码文件，请确保U盘中存在 license.txt");
        m_statusLabel->setStyleSheet("color: #FF4D4F; font-size: 14px; font-weight: 500;");
    }
    
    // 2秒后清除提示
    QTimer::singleShot(2000, this, [this]() {
        m_statusLabel->clear();
    });
}

void LicenseDialog::closeEvent(QCloseEvent* event)
{
    // Prevent closing the window (unless verification succeeds)
    event->ignore();
}

void LicenseDialog::keyPressEvent(QKeyEvent* event)
{
    // Block Alt+F4 and other shortcuts
    if (event->key() == Qt::Key_F4 && (event->modifiers() & Qt::AltModifier)) {
        event->ignore();
        return;
    }
    
    // Block Escape key
    if (event->key() == Qt::Key_Escape) {
        event->ignore();
        return;
    }
    
    // Allow Enter key to trigger registration
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        if (m_licenseEdit->hasFocus()) {
            onRegisterClicked();
            return;
        }
    }
    
    QDialog::keyPressEvent(event);
}

