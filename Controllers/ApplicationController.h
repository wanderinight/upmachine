#pragma once

#include <memory>

class QApplication;
class VirtualKeyboard;
class DatabaseManager;
class PharmQCS;
class KeyboardEventFilter;
struct UserInfo;

/**
 * @brief High level application controller responsible for bootstrapping the
 * PharmQCS UI following the MVC pattern.
 */
class ApplicationController
{
public:
    ApplicationController();
    ~ApplicationController();

    /**
     * @brief Execute the application lifecycle.
     * @return QApplication::exec() result or an early failure code.
     */
    int run(QApplication& app);

private:
    bool ensureLicenseIsValid();
    bool initializeDatabase();
    bool authenticateUser(UserInfo& outUserInfo);
    void handleLogout(QApplication& app);
    void setupVirtualKeyboard(QApplication& app);
    void teardownVirtualKeyboard(QApplication& app);

    std::unique_ptr<VirtualKeyboard> m_virtualKeyboard;
    std::unique_ptr<KeyboardEventFilter> m_keyboardFilter;
    std::unique_ptr<DatabaseManager> m_database;
    std::unique_ptr<PharmQCS> m_mainWindow;
};

