#pragma once

#include <QWidget>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QGroupBox>

class D4ReportDemo;
class RecipePage;
class DatabaseManager;

class ReportPage : public QWidget
{
    Q_OBJECT

public:
    explicit ReportPage(QWidget* parent = nullptr);
    ~ReportPage();
    
    // 设置配方页面指针（用于获取配方数据）
    void setRecipePage(RecipePage* recipePage) { m_recipePage = recipePage; }
    
    // 设置数据库管理器（用于获取生产日志数据）
    void setDatabaseManager(DatabaseManager* dbManager) { m_dbManager = dbManager; }

private slots:
    void onPrintCurrentReport();
    void onPrintBatchReport();
    void onPrintAlertReport();
    void onPrintChangeReport();
    void onPrintDemoReport();
    void onDemoReportGenerated(bool success, const QString& filePath);

private:
    void setupUI();
    void initStyle();

    // UI Components
    QTabWidget* m_tabWidget;

    // Tab pages
    QWidget* m_currentReportTab;
    QWidget* m_batchReportTab;
    QWidget* m_alertReportTab;
    QWidget* m_changeReportTab;

    // Print buttons
    QPushButton* m_printCurrentBtn;
    QPushButton* m_printBatchBtn;
    QPushButton* m_printAlertBtn;
    QPushButton* m_printChangeBtn;
    QPushButton* m_printDemoBtn;

    // Demo report generator
    D4ReportDemo* m_demoGenerator;
    QString m_currentOutputDir;
    
    // Recipe page pointer
    RecipePage* m_recipePage;
    
    // Database manager pointer
    DatabaseManager* m_dbManager;

    // Helper methods
    void setupCurrentReportTab();
    void setupBatchReportTab();
    void setupAlertReportTab();
    void setupChangeReportTab();
    QWidget* createReportTab(const QString& title, QPushButton** printButton);
};
