#pragma once

#include "Views/Common/CollapsibleBox.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QGroupBox>
#include <QScrollArea>
#include <QSpinBox>

// Forward declaration
class MainPage;

class SettingsPage : public QWidget
{
    Q_OBJECT

public:
    explicit SettingsPage(QWidget* parent = nullptr);
    
    // 设置MainPage指针
    void setMainPage(MainPage* mainPage) { m_mainPage = mainPage; }

signals:
    void operationModeChanged(const QString& mode);

public slots:
    void onPlcConnectionStateChanged(bool connected);

private slots:
    void onRunModeChanged();
    void onAccountPermissionChanged();
    void onInterfaceDisplayChanged();
    void onOtherSettingsChanged();
    void onSearchAccount(const QString& text);
    void onAddAccount();
    void onEditAccount();
    void onDeleteAccount();
    void onAccountSelected(QListWidgetItem* item);
    void onPlcConnectClicked();
    void onPlcDisconnectClicked();

private:
    void setupUI();
    void createRunModePanel();
    void createAccountPermissionPanel();
    void createInterfaceDisplayPanel();
    void createOtherSettingsPanel();
    void initStyle();
    void initRunModeCombo();
    void loadAccounts();
    void saveAccounts();

    // 主要布局
    QVBoxLayout* m_mainLayout;
    QScrollArea* m_scrollArea;
    QWidget* m_scrollContent;

    // 运行模式设置
    QGroupBox* m_runModeGroup;
    QComboBox* m_runModeCombo;
    QLabel* m_runModeDescription;

    // 账号权限设置
    QGroupBox* m_accountPermissionGroup;
    QHBoxLayout* m_accountMainLayout;
    QVBoxLayout* m_accountListLayout;
    QVBoxLayout* m_accountControlLayout;

    QLineEdit* m_accountSearchEdit;
    QListWidget* m_accountList;
    QPushButton* m_addAccountBtn;
    QPushButton* m_editAccountBtn;
    QPushButton* m_deleteAccountBtn;

    // 界面显示设置
    QComboBox* m_interfaceDisplayCombo;

    // 其他设置 - PLC连接
    QLineEdit* m_plcIpEdit;
    QSpinBox* m_plcPortSpinBox;
    QSpinBox* m_plcUnitIdSpinBox;
    QPushButton* m_plcConnectBtn;
    QPushButton* m_plcDisconnectBtn;
    QLabel* m_plcConnectionStatusLabel;
    QComboBox* m_otherSettingsCombo;

    // 折叠面板
    CollapsibleBox* m_runModeBox;
    CollapsibleBox* m_accountPermissionBox;
    CollapsibleBox* m_interfaceDisplayBox;
    CollapsibleBox* m_otherSettingsBox;

    // 指向MainPage的指针
    MainPage* m_mainPage;
};