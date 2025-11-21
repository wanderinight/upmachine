#include "PharmQCS.h"
#include "LicenseDialog.h"
#include <QtWidgets/QApplication>
#include <QDebug>
#include <QCryptographicHash>
#include <windows.h>
#include <iostream>
#include <thread>

void runConsoleKeyGen() {
    AllocConsole();
    
    // Set console code page to UTF-8
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    
    FILE* fp;
    freopen_s(&fp, "CONIN$", "r", stdin);
    freopen_s(&fp, "CONOUT$", "w", stdout);
    freopen_s(&fp, "CONOUT$", "w", stderr);

    std::cout << "========================================" << std::endl;
    std::cout << "  License Key Generator Console" << std::endl;
    std::cout << "========================================" << std::endl;

    while (true) {
        std::cout << "\nEnter device serial (type 'exit' to quit): ";
        std::string serial;
        std::getline(std::cin, serial);
        
        // Trim whitespace
        serial.erase(0, serial.find_first_not_of(" \t\r\n"));
        serial.erase(serial.find_last_not_of(" \t\r\n") + 1);

        if (serial == "exit") break;
        if (serial.empty()) continue;

        // Use Qt MD5 directly to avoid COM initialization issues
        QString qSerial = QString::fromStdString(serial);
        QByteArray data = QCryptographicHash::hash(qSerial.toUtf8(), QCryptographicHash::Md5);
        QString md5 = data.toHex().toUpper();
        QString str1 = md5.mid(0, 10);
        QString str2 = md5.mid(10);
        QString license = "5" + str1 + "1" + str2 + "2";

        std::cout << "Device Serial: " << serial << std::endl;
        std::cout << "License Key:   " << license.toStdString() << std::endl;
    }
    
    // Note: Not freeing console to keep it available for debug output
    // FreeConsole(); 
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    
    // 检查是否已授权
    if (!LicenseDialog::checkLicense()) {
        // 启动控制台线程
        std::thread consoleThread(runConsoleKeyGen);
        consoleThread.detach();

        // Display license dialog
        LicenseDialog licenseDialog;
        licenseDialog.showFullScreen();
        licenseDialog.setWindowState(Qt::WindowFullScreen | Qt::WindowActive);
        licenseDialog.activateWindow();
        licenseDialog.raise();
        
        // 如果用户关闭对话框（理论上不会发生，因为禁止关闭），则退出程序
        if (licenseDialog.exec() != QDialog::Accepted) {
            qDebug() << "License verification failed or cancelled";
            return 1;
        }
    }
    
    // 授权验证通过，启动主程序
    PharmQCS window;
    // PharmQCS 构造函数中已经调用了 showFullScreen()，窗口会自动全屏显示
    return app.exec();
}
