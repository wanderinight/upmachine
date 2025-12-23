#pragma once

#include <QWidget>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QGroupBox>

class ReportPage : public QWidget
{
    Q_OBJECT

public:
    explicit ReportPage(QWidget* parent = nullptr);
    ~ReportPage();

private slots:
    void onPrintCurrentReport();
    void onPrintBatchReport();
    void onPrintAlertReport();
    void onPrintChangeReport();
    void onPrintDemoReport();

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

    // Helper methods
    void setupCurrentReportTab();
    void setupBatchReportTab();
    void setupAlertReportTab();
    void setupChangeReportTab();
    QWidget* createReportTab(const QString& title, QPushButton** printButton);
};
