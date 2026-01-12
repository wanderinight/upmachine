#include "LoginDialog.h"
#include <QApplication>
#include <QTimer>
#include <QDebug>
#include <QScreen>
#include <QGuiApplication>

LoginDialog::LoginDialog(DatabaseManager* dbManager, QWidget* parent)
    : QDialog(parent)
    , m_dbManager(dbManager)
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
    
    // Set focus to username field
    m_usernameEdit->setFocus();
}

LoginDialog::~LoginDialog()
{
}

void LoginDialog::setupUI()
{
    // Main layout
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // Header
    QWidget* headerWidget = new QWidget(this);
    headerWidget->setFixedHeight(60);
    headerWidget->setObjectName("LoginHeader");

    QHBoxLayout* headerLayout = new QHBoxLayout(headerWidget);
    headerLayout->setContentsMargins(20, 0, 20, 0);

    m_titleLabel = new QLabel("DITSYN TECHNOLOGY - 用户登录", headerWidget);
    // Upper font: Inter-Bold
    m_titleLabel->setStyleSheet("color: white; font-family: 'Inter'; font-size: 18px; font-weight: bold;");
    headerLayout->addWidget(m_titleLabel);
    headerLayout->addStretch();

    mainLayout->addWidget(headerWidget);

    // Content area
    QWidget* contentWidget = new QWidget(this);
    contentWidget->setObjectName("LoginContent");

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

    // Info label
    // Other font: Inter-Regular
    QLabel* infoLabel = new QLabel("请输入你的凭据以访问系统", contentWidget);
    infoLabel->setStyleSheet("color: #3A96A8; font-family: 'Inter'; font-size: 16px; font-weight: normal;");
    infoLabel->setAlignment(Qt::AlignCenter);
    contentLayout->addWidget(infoLabel);

    // Spacer removed to keep logo close to login box
    // contentLayout->addStretch();

    // Login form frame
    QFrame* loginFrame = new QFrame(contentWidget);
    loginFrame->setObjectName("LoginFrame");
    // Ensure background is light blue-ish as per design implied by user (or just keep white but use requested styling)
    // Looking at the user request "颜色是#3A96A8", this likely applies to the primary brand color (Header, Buttons, Texts).
    // The screenshot usually shows a light background. I'll check initStyle for main background.
    loginFrame->setStyleSheet("QFrame#LoginFrame { background-color: rgba(255, 255, 255, 0.4); border-radius: 8px; padding: 30px; border: none; }");

    QVBoxLayout* loginLayout = new QVBoxLayout(loginFrame);
    loginLayout->setSpacing(20);

    // Username field
    // "用户名": Inter-Bold
    QLabel* usernameLabel = new QLabel("用户名 :", loginFrame);
    usernameLabel->setStyleSheet("color: #3A96A8; font-family: 'Inter'; font-size: 15px; font-weight: bold;");

    m_usernameEdit = new QLineEdit(loginFrame);
    m_usernameEdit->setPlaceholderText("adminA");
    m_usernameEdit->setText("admin"); // Pre-fill
    m_usernameEdit->setStyleSheet(
        "QLineEdit {"
        "    min-height: 45px;"
        "    border: 1px solid #E0E0E0;"
        "    border-radius: 6px;"
        "    padding: 6px 15px;"
        "    background-color: #F0F4F8;"
        "    font-family: 'Inter';"
        "    font-size: 14px;"
        "    color: #333;"
        "    font-weight: normal;" // Inter-Regular
        "}"
        "QLineEdit:focus {"
        "    border: 1px solid #3A96A8;"
        "    background-color: #FFFFFF;"
        "}"
    );

    loginLayout->addWidget(usernameLabel);
    loginLayout->addWidget(m_usernameEdit);

    // Password field
    // "密码": Inter-Bold
    QLabel* passwordLabel = new QLabel("密码 :", loginFrame);
    passwordLabel->setStyleSheet("color: #3A96A8; font-family: 'Inter'; font-size: 15px; font-weight: bold;");

    m_passwordEdit = new QLineEdit(loginFrame);
    m_passwordEdit->setPlaceholderText("........");
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_passwordEdit->setText("Admin123!"); // Pre-fill
    m_passwordEdit->setStyleSheet(
        "QLineEdit {"
        "    min-height: 45px;"
        "    border: 1px solid #E0E0E0;"
        "    border-radius: 6px;"
        "    padding: 6px 15px;"
        "    background-color: #F0F4F8;"
        "    font-family: 'Inter';"
        "    font-size: 14px;"
        "    color: #333;"
        "    font-weight: normal;" // Inter-Regular
        "}"
        "QLineEdit:focus {"
        "    border: 1px solid #3A96A8;"
        "    background-color: #FFFFFF;"
        "}"
    );

    loginLayout->addWidget(passwordLabel);
    loginLayout->addWidget(m_passwordEdit);

    loginLayout->addSpacing(10);

    // Login button
    // "登录": Inter-Bold
    m_loginBtn = new QPushButton("登 陆", loginFrame);
    m_loginBtn->setFixedHeight(50);
    m_loginBtn->setCursor(Qt::PointingHandCursor);
    m_loginBtn->setStyleSheet(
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

    m_loginBtn->setFixedWidth(200);
    loginLayout->addWidget(m_loginBtn, 0, Qt::AlignCenter);

    contentLayout->addWidget(loginFrame);

    // Status label
    m_statusLabel = new QLabel("", contentWidget);
    m_statusLabel->setStyleSheet("color: #FF4D4F; font-family: 'Inter'; font-size: 14px; font-weight: normal;");
    m_statusLabel->setAlignment(Qt::AlignCenter);
    m_statusLabel->setWordWrap(true);
    contentLayout->addWidget(m_statusLabel);

    contentLayout->addStretch();

    mainLayout->addWidget(contentWidget);

    // Footer status bar
    QWidget* footerWidget = new QWidget(this);
    footerWidget->setFixedHeight(40);
    footerWidget->setObjectName("LoginFooter");

    QHBoxLayout* footerLayout = new QHBoxLayout(footerWidget);
    footerLayout->setContentsMargins(20, 0, 20, 0);

    QLabel* footerLabel = new QLabel("© 2024 DITSYN TECHNOLOGY - 禁止未经授权访问", footerWidget);
    footerLabel->setStyleSheet("color: #FFFFFF; font-family: 'Inter'; font-size: 12px; font-weight: normal;");
    footerLayout->addWidget(footerLabel);

    mainLayout->addWidget(footerWidget);

    // Connect signals
    connect(m_loginBtn, &QPushButton::clicked, this, &LoginDialog::onLoginClicked);
}

void LoginDialog::initStyle()
{
    QString qss = R"(
        QDialog {
            background-color: #DDEEFF; /* Light blueish background */
        }
        
        QWidget#LoginHeader {
            background-color: #3A96A8;
            border: none;
        }
        
        QWidget#LoginContent {
            background-color: #DDEEFF; /* Match dialog background */
        }
        
        QWidget#LoginFooter {
            background-color: #3A96A8;
            border: none;
        }
        
        QFrame#LoginFrame {
            background-color: rgba(255, 255, 255, 0.4);
            border-radius: 10px;
        }
    )";
    setStyleSheet(qss);
}

void LoginDialog::onLoginClicked()
{
    QString username = m_usernameEdit->text().trimmed();
    QString password = m_passwordEdit->text();
    
    if (username.isEmpty()) {
        m_statusLabel->setText("错误：请输入用户名");
        m_statusLabel->setStyleSheet("color: #FF4D4F; font-size: 14px; font-weight: 500;");
        return;
    }
    
    if (password.isEmpty()) {
        m_statusLabel->setText("错误：请输入密码");
        m_statusLabel->setStyleSheet("color: #FF4D4F; font-size: 14px; font-weight: 500;");
        return;
    }
    
    // Validate user credentials
    if (m_dbManager->validateUser(username, password, m_userInfo)) {
        m_statusLabel->setText("✓ 登录成功！正在加载应用程序...");
        m_statusLabel->setStyleSheet("color: #52C41A; font-size: 14px; font-weight: 500;");
        
        // Delay to show success message
        QTimer::singleShot(500, this, [this]() {
            accept();
        });
    } else {
        m_statusLabel->setText("错误：用户名或密码无效");
        m_statusLabel->setStyleSheet("color: #FF4D4F; font-size: 14px; font-weight: 500;");
        m_passwordEdit->clear();
        m_passwordEdit->setFocus();
    }
}

void LoginDialog::closeEvent(QCloseEvent* event)
{
    // Prevent closing the window (unless verification succeeds)
    event->ignore();
}

void LoginDialog::keyPressEvent(QKeyEvent* event)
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
    
    // Allow Enter key to trigger login
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        onLoginClicked();
        return;
    }
    
    QDialog::keyPressEvent(event);
}
