#include "Controllers/ApplicationController.h"

#include <QApplication>
#include <QDebug>
#include <QDialog>
#include <QMessageBox>
#include <QObject>
#include <QTimer>
#include <QDateTime>

#include "Controllers/KeyboardEventFilter.h"
#include "Models/Auth/DatabaseManager.h"
#include "Views/Auth/LicenseDialog.h"
#include "Views/Auth/LoginDialog.h"
#include "Views/Shell/PharmQCS.h"
#include "Views/Common/VirtualKeyboard.h"
#include <QCoreApplication>
#include <QDir>

ApplicationController::ApplicationController() = default;

ApplicationController::~ApplicationController()
{
    // QApplication::instance() returns QCoreApplication*, so we need a safe cast
    if (auto* coreApp = QCoreApplication::instance()) {
        if (auto* app = qobject_cast<QApplication*>(coreApp)) {
            teardownVirtualKeyboard(*app);
        }
    }
}

int ApplicationController::run(QApplication& app)
{
    setupVirtualKeyboard(app);

    if (!ensureLicenseIsValid()) {
        return 1;
    }

    if (!initializeDatabase()) {
        QMessageBox::critical(nullptr,
                              QObject::tr("Database Error"),
                              QObject::tr("Failed to initialize database. Please check permissions and try again."));
        return 1;
    }

    // 记录系统开机
    if (m_database) {
        QString bootTime = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");
        m_database->insertChangeLog(1, "控制", QString("系统开机 - %1").arg(bootTime));
        qDebug() << "System boot logged at:" << bootTime;
    }

    UserInfo userInfo;
    if (!authenticateUser(userInfo)) {
        return 1;
    }

    m_mainWindow = std::make_unique<PharmQCS>();
    m_mainWindow->setUserInfo(userInfo);

    // 设置数据库管理器到主窗口（用于报告页面获取生产日志数据）
    m_mainWindow->setDatabaseManager(m_database.get());

    // 连接退出登录信号
    QObject::connect(m_mainWindow.get(), &PharmQCS::logoutRequested, [this, &app]() {
        handleLogout(app);
    });

    return app.exec();
}

bool ApplicationController::ensureLicenseIsValid()
{
    if (LicenseDialog::checkLicense()) {
        return true;
    }

    LicenseDialog licenseDialog;
    licenseDialog.showFullScreen();
    licenseDialog.setWindowState(Qt::WindowFullScreen | Qt::WindowActive);
    licenseDialog.activateWindow();
    licenseDialog.raise();

    const bool accepted = (licenseDialog.exec() == QDialog::Accepted);
    if (!accepted) {
        qWarning() << "License verification failed or cancelled";
    }
    return accepted;
}

bool ApplicationController::initializeDatabase()
{
    m_database = std::make_unique<DatabaseManager>();
    return m_database->initDatabase();
}

bool ApplicationController::authenticateUser(UserInfo& outUserInfo)
{
    if (!m_database) {
        return false;
    }

    LoginDialog loginDialog(m_database.get());
    loginDialog.showFullScreen();
    loginDialog.setWindowState(Qt::WindowFullScreen | Qt::WindowActive);
    loginDialog.activateWindow();
    loginDialog.raise();

    if (loginDialog.exec() != QDialog::Accepted) {
        qWarning() << "Login cancelled or failed";
        return false;
    }

    outUserInfo = loginDialog.getLoggedInUser();
    qDebug() << "User logged in:" << outUserInfo.username
             << "Real name:" << outUserInfo.realName
             << "Roles:" << outUserInfo.roleNames.join(", ");
    return true;
}

void ApplicationController::handleLogout(QApplication& app)
{
    if (!m_mainWindow) {
        return;
    }

    // 关闭所有与主窗口相关的模态对话框（如 QMessageBox）
    const auto topLevelWidgets = QApplication::topLevelWidgets();
    for (QWidget* widget : topLevelWidgets) {
        // 跳过主窗口本身
        if (widget == m_mainWindow.get()) {
            continue;
        }
        // 关闭所有其他顶层窗口（包括 QMessageBox）
        if (widget->isVisible()) {
            widget->close();
        }
    }

    // 处理事件队列，确保对话框已关闭
    QApplication::processEvents();

    // 隐藏主窗口
    m_mainWindow->hide();

    // 使用延迟来确保主窗口完全隐藏后再显示登录对话框
    QTimer::singleShot(100, [this, &app]() {
        // 显示登录对话框
        UserInfo userInfo;
        if (authenticateUser(userInfo)) {
            // 登录成功，更新用户信息并重新显示主窗口
            m_mainWindow->setUserInfo(userInfo);
            m_mainWindow->showFullScreen();
        } else {
            // 登录取消或失败，退出应用
            app.quit();
        }
    });
}

void ApplicationController::setupVirtualKeyboard(QApplication& app)
{
    m_virtualKeyboard = std::make_unique<VirtualKeyboard>();
    m_keyboardFilter = std::make_unique<KeyboardEventFilter>(m_virtualKeyboard.get(), &app);
    app.installEventFilter(m_keyboardFilter.get());
}

void ApplicationController::teardownVirtualKeyboard(QApplication& app)
{
    if (m_keyboardFilter) {
        app.removeEventFilter(m_keyboardFilter.get());
        m_keyboardFilter.reset();
    }

    m_virtualKeyboard.reset();
}

