#pragma once

#include <QWidget>
#include <QTabWidget>
#include <QLineEdit>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QGroupBox>
#include "Models/Auth/DatabaseManager.h"

class UserPage : public QWidget
{
    Q_OBJECT

public:
    explicit UserPage(QWidget* parent = nullptr);
    ~UserPage();

private slots:
    void onGroupSearchTextChanged(const QString& text);
    void onUserSearchTextChanged(const QString& text);
    void refreshGroupList();
    void refreshUserList();

private:
    void setupUI();
    void initStyle();

    // UI Components
    QTabWidget* m_tabWidget;

    // Group Tab
    QWidget* m_groupTab;
    QLineEdit* m_groupSearchEdit;
    QTableWidget* m_groupTable;
    QLabel* m_groupStatsLabel;

    // User Tab
    QWidget* m_userTab;
    QLineEdit* m_userSearchEdit;
    QTableWidget* m_userTable;
    QLabel* m_userStatsLabel;

    // Database Manager
    DatabaseManager* m_dbManager;

    // Helper methods
    void setupGroupTab();
    void setupUserTab();
    void populateGroupTable(const QString& keyword = "");
    void populateUserTable(const QString& keyword = "");
};