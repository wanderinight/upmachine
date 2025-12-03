#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QKeyEvent>
#include <QCloseEvent>
#include "Models/Auth/DatabaseManager.h"

class LoginDialog : public QDialog
{
    Q_OBJECT

public:
    explicit LoginDialog(DatabaseManager* dbManager, QWidget* parent = nullptr);
    ~LoginDialog();

    // Get logged in user information
    UserInfo getLoggedInUser() const { return m_userInfo; }

protected:
    void closeEvent(QCloseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private slots:
    void onLoginClicked();

private:
    void setupUI();
    void initStyle();

    // UI components
    QLabel* m_titleLabel;
    QLineEdit* m_usernameEdit;
    QLineEdit* m_passwordEdit;
    QPushButton* m_loginBtn;
    QLabel* m_statusLabel;

    // Database manager
    DatabaseManager* m_dbManager;
    UserInfo m_userInfo;
};

#endif // LOGINDIALOG_H
