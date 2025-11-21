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
    headerWidget->setFixedHeight(120);
    headerWidget->setObjectName("LoginHeader");

    QHBoxLayout* headerLayout = new QHBoxLayout(headerWidget);
    headerLayout->setContentsMargins(30, 10, 30, 10);

    m_titleLabel = new QLabel("SOTAX PHARM QCS - User Login", headerWidget);
    m_titleLabel->setStyleSheet("color: white; font-size: 28px; font-weight: bold; letter-spacing: 1px;");
    headerLayout->addWidget(m_titleLabel);
    headerLayout->addStretch();

    mainLayout->addWidget(headerWidget);

    // Content area
    QWidget* contentWidget = new QWidget(this);
    contentWidget->setObjectName("LoginContent");

    QVBoxLayout* contentLayout = new QVBoxLayout(contentWidget);
    contentLayout->setContentsMargins(100, 80, 100, 80);
    contentLayout->setSpacing(40);

    // Info label
    QLabel* infoLabel = new QLabel("Please enter your credentials to access the system", contentWidget);
    infoLabel->setStyleSheet("color: #333; font-size: 18px; font-weight: 500;");
    infoLabel->setAlignment(Qt::AlignCenter);
    contentLayout->addWidget(infoLabel);

    contentLayout->addStretch();

    // Login form frame
    QFrame* loginFrame = new QFrame(contentWidget);
    loginFrame->setObjectName("LoginFrame");
    loginFrame->setStyleSheet("QFrame { background-color: white; border-radius: 10px; padding: 25px; border: 1px solid #E0E0E0; }");

    QVBoxLayout* loginLayout = new QVBoxLayout(loginFrame);
    loginLayout->setSpacing(20);

    // Username field
    QLabel* usernameLabel = new QLabel("Username:", loginFrame);
    usernameLabel->setStyleSheet("color: #262626; font-size: 15px; font-weight: 600;");

    m_usernameEdit = new QLineEdit(loginFrame);
    m_usernameEdit->setPlaceholderText("Enter your username");
    m_usernameEdit->setText("admin"); // Pre-fill for testing
    m_usernameEdit->setStyleSheet(
        "QLineEdit {"
        "    min-height: 45px;"
        "    border: 2px solid #D9D9D9;"
        "    border-radius: 6px;"
        "    padding: 8px 16px;"
        "    background-color: #FFFFFF;"
        "    font-size: 14px;"
        "    color: #262626;"
        "}"
        "QLineEdit:hover {"
        "    border-color: #40A9FF;"
        "}"
        "QLineEdit:focus {"
        "    border-color: #1890FF;"
        "    border-width: 2px;"
        "}"
    );

    loginLayout->addWidget(usernameLabel);
    loginLayout->addWidget(m_usernameEdit);

    // Password field
    QLabel* passwordLabel = new QLabel("Password:", loginFrame);
    passwordLabel->setStyleSheet("color: #262626; font-size: 15px; font-weight: 600;");

    m_passwordEdit = new QLineEdit(loginFrame);
    m_passwordEdit->setPlaceholderText("Enter your password");
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_passwordEdit->setText("Admin123!"); // Pre-fill for testing
    m_passwordEdit->setStyleSheet(
        "QLineEdit {"
        "    min-height: 45px;"
        "    border: 2px solid #D9D9D9;"
        "    border-radius: 6px;"
        "    padding: 8px 16px;"
        "    background-color: #FFFFFF;"
        "    font-size: 14px;"
        "    color: #262626;"
        "}"
        "QLineEdit:hover {"
        "    border-color: #40A9FF;"
        "}"
        "QLineEdit:focus {"
        "    border-color: #1890FF;"
        "    border-width: 2px;"
        "}"
    );

    loginLayout->addWidget(passwordLabel);
    loginLayout->addWidget(m_passwordEdit);

    // Login button
    m_loginBtn = new QPushButton("Login", loginFrame);
    m_loginBtn->setFixedSize(220, 52);
    m_loginBtn->setStyleSheet(
        "QPushButton {"
        "    background-color: #1890FF;"
        "    color: white;"
        "    border: none;"
        "    border-radius: 6px;"
        "    font-size: 18px;"
        "    font-weight: 600;"
        "}"
        "QPushButton:hover {"
        "    background-color: #40A9FF;"
        "}"
        "QPushButton:pressed {"
        "    background-color: #096DD9;"
        "}"
    );

    loginLayout->addWidget(m_loginBtn, 0, Qt::AlignHCenter);

    contentLayout->addWidget(loginFrame);

    // Status label
    m_statusLabel = new QLabel("", contentWidget);
    m_statusLabel->setStyleSheet("color: #FF4D4F; font-size: 16px; font-weight: 500;");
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
    footerLayout->setContentsMargins(30, 0, 30, 0);

    QLabel* footerLabel = new QLabel("© 2024 SOTAX PHARM QCS - Unauthorized access prohibited", footerWidget);
    footerLabel->setStyleSheet("color: #E0E0E0; font-size: 14px;");
    footerLayout->addWidget(footerLabel);

    mainLayout->addWidget(footerWidget);

    // Connect signals
    connect(m_loginBtn, &QPushButton::clicked, this, &LoginDialog::onLoginClicked);
}

void LoginDialog::initStyle()
{
    QString qss = R"(
        QDialog {
            background-color: #F5F7FA;
        }
        
        QWidget#LoginHeader {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, 
                stop:0 #1a1a1a, stop:1 #2d2d2d);
            border-bottom: 2px solid #0066cc;
        }
        
        QWidget#LoginContent {
            background-color: #F5F7FA;
        }
        
        QWidget#LoginFooter {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, 
                stop:0 #3a3a3a, stop:1 #2d2d2d);
            border-top: 1px solid #4a4a4a;
        }
        
        QFrame#LoginFrame {
            background-color: white;
            border-radius: 10px;
            padding: 25px;
            border: 1px solid #E0E0E0;
        }
    )";
    setStyleSheet(qss);
}

void LoginDialog::onLoginClicked()
{
    QString username = m_usernameEdit->text().trimmed();
    QString password = m_passwordEdit->text();
    
    if (username.isEmpty()) {
        m_statusLabel->setText("Error: Please enter username");
        m_statusLabel->setStyleSheet("color: #FF4D4F; font-size: 16px; font-weight: 500;");
        return;
    }
    
    if (password.isEmpty()) {
        m_statusLabel->setText("Error: Please enter password");
        m_statusLabel->setStyleSheet("color: #FF4D4F; font-size: 16px; font-weight: 500;");
        return;
    }
    
    // Validate user credentials
    if (m_dbManager->validateUser(username, password, m_userInfo)) {
        m_statusLabel->setText("✓ Login successful! Loading application...");
        m_statusLabel->setStyleSheet("color: #52C41A; font-size: 16px; font-weight: 500;");
        
        // Delay to show success message
        QTimer::singleShot(500, this, [this]() {
            accept();
        });
    } else {
        m_statusLabel->setText("Error: Invalid username or password");
        m_statusLabel->setStyleSheet("color: #FF4D4F; font-size: 16px; font-weight: 500;");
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
