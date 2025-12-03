#include "Controllers/ApplicationController.h"

#include <QApplication>
#include <QDebug>
#include <QDialog>
#include <QMessageBox>
#include <QObject>

#include "Controllers/KeyboardEventFilter.h"
#include "Models/Auth/DatabaseManager.h"
#include "Views/Auth/LicenseDialog.h"
#include "Views/Auth/LoginDialog.h"
#include "Views/Shell/PharmQCS.h"
#include "Views/Common/VirtualKeyboard.h"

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

    UserInfo userInfo;
    if (!authenticateUser(userInfo)) {
        return 1;
    }

    m_mainWindow = std::make_unique<PharmQCS>();
    m_mainWindow->setUserInfo(userInfo);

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

