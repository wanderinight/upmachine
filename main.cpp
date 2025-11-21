#include "PharmQCS.h"
#include "LicenseDialog.h"
#include "LoginDialog.h"
#include "DatabaseManager.h"
#include "DeviceLock.h"
#include <QApplication>
#include <QDebug>
#include <QMessageBox>
#include <thread>
#include <windows.h>
#include <QCryptographicHash>
#include <iostream>
#include <string>

void runConsoleKeyGen()
{
    // Allocate console window
    if (!AllocConsole()) {
        return;
    }

    // Set console to UTF-8
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    // Redirect stdout to console
    FILE* stream;
    freopen_s(&stream, "CONOUT$", "w", stdout);

    std::cout << "========================================" << std::endl;
    std::cout << "  License Key Generator" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << std::endl;
    std::cout << "Please enter the device serial number to generate license key:" << std::endl;
    std::cout << std::endl;

    while (true) {
        std::cout << "Device Serial: ";
        std::string serialInput;
        std::getline(std::cin, serialInput);

        if (serialInput.empty()) {
            std::cout << "Serial number cannot be empty, please re-enter" << std::endl;
            continue;
        }

        QString serial = QString::fromStdString(serialInput);
        QByteArray hash = QCryptographicHash::hash(serial.toUtf8(), QCryptographicHash::Md5);
        QString licenseKey = hash.toHex().toUpper();

        std::cout << std::endl;
        std::cout << "Generated License Key:" << std::endl;
        std::cout << licenseKey.toStdString() << std::endl;
        std::cout << std::endl;
        std::cout << "========================================" << std::endl;
        std::cout << std::endl;
    }

    // Note: Not freeing console to keep it available for debug output
    // FreeConsole(); 
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    
    // Step 1: Check license authorization
    if (!LicenseDialog::checkLicense()) {
        // Start console thread
        std::thread consoleThread(runConsoleKeyGen);
        consoleThread.detach();

        // Display license dialog
        LicenseDialog licenseDialog;
        licenseDialog.showFullScreen();
        licenseDialog.setWindowState(Qt::WindowFullScreen | Qt::WindowActive);
        licenseDialog.activateWindow();
        licenseDialog.raise();
        
        // If user closes dialog (theoretically won't happen because closing is disabled), exit program
        if (licenseDialog.exec() != QDialog::Accepted) {
            qDebug() << "License verification failed or cancelled";
            return 1;
        }
    }
    
    // Step 2: Initialize database
    DatabaseManager dbManager;
    if (!dbManager.initDatabase()) {
        QMessageBox::critical(nullptr, "Database Error", 
            "Failed to initialize database. Please check permissions and try again.");
        return 1;
    }
    
    // Step 3: Show login dialog
    LoginDialog loginDialog(&dbManager);
    loginDialog.showFullScreen();
    loginDialog.setWindowState(Qt::WindowFullScreen | Qt::WindowActive);
    loginDialog.activateWindow();
    loginDialog.raise();
    
    if (loginDialog.exec() != QDialog::Accepted) {
        qDebug() << "Login cancelled or failed";
        return 1;
    }
    
    // Get logged in user information
    UserInfo userInfo = loginDialog.getLoggedInUser();
    qDebug() << "User logged in:" << userInfo.username 
             << "Real name:" << userInfo.realName
             << "Roles:" << userInfo.roleNames.join(", ");
    
    // Step 4: Start main application
    PharmQCS window;
    window.setUserInfo(userInfo);
    // PharmQCS constructor already calls showFullScreen(), window will automatically display fullscreen
    
    return app.exec();
}
