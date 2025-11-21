#pragma once

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QTimer>
#include <QDateTime>
#include "DatabaseManager.h" // For UserInfo struct

class MainPage : public QWidget
{
    Q_OBJECT

public:
    explicit MainPage(QWidget *parent = nullptr);
    ~MainPage();

    // Update user info display
    void setUserInfo(const UserInfo& userInfo);

private slots:
    void updateDateTime();
    void onStartClicked();
    void onStopClicked();

private:
    void setupUI();
    void initStyle();

    // Header Info
    QLabel* m_operatorLabel;
    QLabel* m_permissionLabel;
    QLabel* m_dateLabel;
    QTimer* m_timer;

    // Machine Parameters (Placeholders for now)
    QLineEdit* m_productNameEdit;
    QLineEdit* m_recipeEdit;
    QLineEdit* m_runModeEdit;
    QLineEdit* m_sampleRetentionEdit; // Yes/No

    // Real-time Data
    QLabel* m_weightLabel;
    QLabel* m_thicknessLabel;
    QLabel* m_diameterLabel;
    QLabel* m_hardnessLabel;
    
    QLabel* m_materialCupLabel;
    QLabel* m_sampleCupLabel;

    // Controls
    QPushButton* m_startBtn;
    QPushButton* m_stopBtn;
};
