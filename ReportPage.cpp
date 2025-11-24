#include "ReportPage.h"
#include <QMessageBox>
#include <QDebug>

ReportPage::ReportPage(QWidget* parent)
    : QWidget(parent)
    , m_printCurrentBtn(nullptr)
    , m_printBatchBtn(nullptr)
    , m_printAlertBtn(nullptr)
    , m_printChangeBtn(nullptr)
{
    setupUI();
    initStyle();
}

ReportPage::~ReportPage()
{
}

void ReportPage::setupUI()
{
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(20);

    // 创建标签页
    m_tabWidget = new QTabWidget(this);
    m_tabWidget->setObjectName("ReportPageTabs");

    setupCurrentReportTab();
    setupBatchReportTab();
    setupAlertReportTab();
    setupChangeReportTab();

    mainLayout->addWidget(m_tabWidget);
}

void ReportPage::setupCurrentReportTab()
{
    m_currentReportTab = createReportTab("当前报告", &m_printCurrentBtn);
    connect(m_printCurrentBtn, &QPushButton::clicked, this, &ReportPage::onPrintCurrentReport);
    m_tabWidget->addTab(m_currentReportTab, "当前报告");
}

void ReportPage::setupBatchReportTab()
{
    m_batchReportTab = createReportTab("批次报告", &m_printBatchBtn);
    connect(m_printBatchBtn, &QPushButton::clicked, this, &ReportPage::onPrintBatchReport);
    m_tabWidget->addTab(m_batchReportTab, "批次报告");
}

void ReportPage::setupAlertReportTab()
{
    m_alertReportTab = createReportTab("警报报告", &m_printAlertBtn);
    connect(m_printAlertBtn, &QPushButton::clicked, this, &ReportPage::onPrintAlertReport);
    m_tabWidget->addTab(m_alertReportTab, "警报报告");
}

void ReportPage::setupChangeReportTab()
{
    m_changeReportTab = createReportTab("更改报告", &m_printChangeBtn);
    connect(m_printChangeBtn, &QPushButton::clicked, this, &ReportPage::onPrintChangeReport);
    m_tabWidget->addTab(m_changeReportTab, "更改报告");
}

QWidget* ReportPage::createReportTab(const QString& title, QPushButton** printButton)
{
    QWidget* tab = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(tab);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(20);

    // 内容区域 - 使用 QGroupBox
    QGroupBox* contentGroup = new QGroupBox(title + "内容", tab);
    QVBoxLayout* contentLayout = new QVBoxLayout(contentGroup);
    
    QLabel* placeholderLabel = new QLabel("报告内容区域", contentGroup);
    placeholderLabel->setAlignment(Qt::AlignCenter);
    placeholderLabel->setStyleSheet("color: #999; font-size: 24px;");
    contentLayout->addWidget(placeholderLabel);
    
    layout->addWidget(contentGroup);

    // 底部按钮区域
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();
    
    *printButton = new QPushButton("打印报告", tab);
    (*printButton)->setFixedSize(120, 50);
    (*printButton)->setCursor(Qt::PointingHandCursor);
    buttonLayout->addWidget(*printButton);
    
    layout->addLayout(buttonLayout);

    return tab;
}

void ReportPage::onPrintCurrentReport()
{
    QMessageBox::information(this, "打印报告", "正在打印当前报告...");
    qDebug() << "打印当前报告";
}

void ReportPage::onPrintBatchReport()
{
    QMessageBox::information(this, "打印报告", "正在打印批次报告...");
    qDebug() << "打印批次报告";
}

void ReportPage::onPrintAlertReport()
{
    QMessageBox::information(this, "打印报告", "正在打印警报报告...");
    qDebug() << "打印警报报告";
}

void ReportPage::onPrintChangeReport()
{
    QMessageBox::information(this, "打印报告", "正在打印更改报告...");
    qDebug() << "打印更改报告";
}

void ReportPage::initStyle()
{
    setStyleSheet(R"(
        /* ==================== GroupBox 样式 - 与主页面一致 ==================== */
        QGroupBox {
            font-weight: bold;
            border: 1px solid #ccc;
            border-radius: 6px;
            margin-top: 10px;
            padding-top: 15px;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top left;
            padding: 0 5px;
            left: 10px; 
        }
        
        /* ==================== 标签页样式 ==================== */
        QTabWidget#ReportPageTabs {
            background-color: transparent;
            border: none;
        }
        
        QTabWidget#ReportPageTabs::pane {
            border: 1px solid #ccc;
            background-color: #FFFFFF;
            border-radius: 6px;
        }
        
        QTabBar::tab {
            background-color: #f0f0f0;
            color: #333;
            padding: 10px 20px;
            margin-right: 2px;
            border-top-left-radius: 6px;
            border-top-right-radius: 6px;
            font-size: 14px;
            font-weight: bold;
            border: 1px solid #ccc;
            border-bottom: none;
        }
        
        QTabBar::tab:hover {
            background-color: #e0e0e0;
        }
        
        QTabBar::tab:selected {
            background-color: #FFFFFF;
            color: #333;
            border-bottom: 1px solid #FFFFFF;
            margin-bottom: -1px;
        }
        
        /* ==================== 标签样式 ==================== */
        QLabel {
            font-size: 14px;
        }
        
        /* ==================== 按钮样式 ==================== */
        QPushButton {
            padding: 8px 16px;
            border: 1px solid #ccc;
            border-radius: 4px;
            font-size: 14px;
            background-color: #52C41A;
            color: white;
            font-weight: bold;
        }
        
        QPushButton:hover {
            background-color: #73D13D;
            border-color: #52C41A;
        }
        
        QPushButton:pressed {
            background-color: #389E0D;
        }
        
        /* ==================== 滚动条样式 ==================== */
        QScrollBar:vertical {
            border: none;
            background-color: #f0f0f0;
            width: 12px;
            border-radius: 6px;
            margin: 0;
        }
        
        QScrollBar::handle:vertical {
            background-color: #ccc;
            border-radius: 6px;
            min-height: 30px;
        }
        
        QScrollBar::handle:vertical:hover {
            background-color: #999;
        }
        
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            border: none;
            background: none;
            height: 0px;
        }
        
        QScrollBar:horizontal {
            border: none;
            background-color: #f0f0f0;
            height: 12px;
            border-radius: 6px;
            margin: 0;
        }
        
        QScrollBar::handle:horizontal {
            background-color: #ccc;
            border-radius: 6px;
            min-width: 30px;
        }
        
        QScrollBar::handle:horizontal:hover {
            background-color: #999;
        }
        
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
            border: none;
            background: none;
            width: 0px;
        }
    )");
}
