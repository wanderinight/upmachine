#include "ReportPage.h"
#include "D4ReportDemo.h"
#include "Views/Recipes/RecipePage.h"
#include <QMessageBox>
#include <QDebug>
#include <QHeaderView>
#include <QFileDialog>
#include <QTextStream>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QCoreApplication>
#include <QDir>
#include <QDateTime>
#include <QDesktopServices>
#include <QUrl>
#include "Models/Auth/DatabaseManager.h"

ReportPage::ReportPage(QWidget* parent)
    : QWidget(parent)
    , m_printCurrentBtn(nullptr)
    , m_printBatchBtn(nullptr)
    , m_printAlertBtn(nullptr)
    , m_printChangeBtn(nullptr)
    , m_printDemoBtn(nullptr)
    , m_demoGenerator(nullptr)
    , m_recipePage(nullptr)
    , m_dbManager(nullptr)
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

    m_tabWidget = new QTabWidget(this);
    m_tabWidget->setObjectName("ReportPageTabs");

    setupCurrentReportTab();
    setupBatchReportTab();
    setupAlertReportTab();

    // 更改报告页：替换为表格视图
    QWidget* tab = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(tab);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(20);

    QGroupBox* contentGroup = new QGroupBox("更改记录", tab);
    QVBoxLayout* contentLayout = new QVBoxLayout(contentGroup);

    QTableWidget* table = new QTableWidget(contentGroup);
    table->setColumnCount(4);
    table->setHorizontalHeaderLabels({"用户ID","时间","类型","细节"});
    table->horizontalHeader()->setStretchLastSection(true);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->verticalHeader()->setVisible(false);

    contentLayout->addWidget(table);
    layout->addWidget(contentGroup);

    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();

    m_printChangeBtn = new QPushButton("打印报告", tab);
    m_printChangeBtn->setFixedSize(120, 50);
    m_printChangeBtn->setCursor(Qt::PointingHandCursor);
    buttonLayout->addWidget(m_printChangeBtn);
    layout->addLayout(buttonLayout);

    connect(m_printChangeBtn, &QPushButton::clicked, this, &ReportPage::onPrintChangeReport);

    // 加载数据库数据
    DatabaseManager localDb;
    if (localDb.initDatabase()) {
        QList<QVariantMap> logs = localDb.getChangeLog();
        table->setRowCount(logs.size());
        for (int i = 0; i < logs.size(); ++i) {
            const auto& m = logs[i];
            table->setItem(i, 0, new QTableWidgetItem(QString::number(m.value("user_id").toInt())));
            table->setItem(i, 1, new QTableWidgetItem(m.value("change_time").toString()));
            table->setItem(i, 2, new QTableWidgetItem(m.value("change_type").toString()));
            table->setItem(i, 3, new QTableWidgetItem(m.value("change_details").toString()));
        }
        table->resizeColumnsToContents();
    }

    m_tabWidget->addTab(tab, "更改报告");

    mainLayout->addWidget(m_tabWidget);
}

void ReportPage::setupCurrentReportTab()
{
    QWidget* tab = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(tab);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(20);

    QGroupBox* contentGroup = new QGroupBox("当前报告内容", tab);
    QVBoxLayout* contentLayout = new QVBoxLayout(contentGroup);

    QLabel* placeholderLabel = new QLabel("报告内容区域", contentGroup);
    placeholderLabel->setAlignment(Qt::AlignCenter);
    placeholderLabel->setStyleSheet("color: #999; font-size: 24px;");
    contentLayout->addWidget(placeholderLabel);

    layout->addWidget(contentGroup);

    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();

    // 打印Demo报告按钮
    m_printDemoBtn = new QPushButton("打印Demo报告", tab);
    m_printDemoBtn->setFixedSize(140, 50);
    m_printDemoBtn->setCursor(Qt::PointingHandCursor);
    m_printDemoBtn->setObjectName("DemoButton");
    buttonLayout->addWidget(m_printDemoBtn);

    // 打印报告按钮
    m_printCurrentBtn = new QPushButton("打印报告", tab);
    m_printCurrentBtn->setFixedSize(120, 50);
    m_printCurrentBtn->setCursor(Qt::PointingHandCursor);
    buttonLayout->addWidget(m_printCurrentBtn);

    layout->addLayout(buttonLayout);

    connect(m_printDemoBtn, &QPushButton::clicked, this, &ReportPage::onPrintDemoReport);
    connect(m_printCurrentBtn, &QPushButton::clicked, this, &ReportPage::onPrintCurrentReport);
    
    m_currentReportTab = tab;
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

QWidget* ReportPage::createReportTab(const QString& title, QPushButton** printButton)
{
    QWidget* tab = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(tab);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(20);

    QGroupBox* contentGroup = new QGroupBox(title + "内容", tab);
    QVBoxLayout* contentLayout = new QVBoxLayout(contentGroup);

    QLabel* placeholderLabel = new QLabel("报告内容区域", contentGroup);
    placeholderLabel->setAlignment(Qt::AlignCenter);
    placeholderLabel->setStyleSheet("color: #999; font-size: 24px;");
    contentLayout->addWidget(placeholderLabel);

    layout->addWidget(contentGroup);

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

void ReportPage::onPrintDemoReport()
{
    // 禁用按钮防止重复点击
    m_printDemoBtn->setEnabled(false);
    m_printDemoBtn->setText("生成中...");
    
    // 获取输出目录
    QString appDir = QCoreApplication::applicationDirPath();
    m_currentOutputDir = appDir + "/resourses/批次报告pdf";
    
    // 确保目录存在
    QDir dir(m_currentOutputDir);
    if (!dir.exists()) {
        dir.mkpath(".");
    }
    
    // 生成带时间戳的文件名
    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");
    QString filePath = m_currentOutputDir + "/D4_Demo_Report_" + timestamp + ".pdf";
    
    qDebug() << "正在生成Demo报告:" << filePath;
    qDebug() << "配方页面指针:" << m_recipePage;
    qDebug() << "数据库管理器指针:" << m_dbManager;
    
    // 创建生成器
    if (m_demoGenerator) {
        m_demoGenerator->deleteLater();
    }
    m_demoGenerator = new D4ReportDemo(this);
    
    // 设置数据库管理器（用于获取生产日志数据）
    m_demoGenerator->setDatabaseManager(m_dbManager);
    
    connect(m_demoGenerator, &D4ReportDemo::reportGenerated, 
            this, &ReportPage::onDemoReportGenerated);
    
    // 如果有配方页面，从配方页面获取数据
    if (m_recipePage) {
        qDebug() << "从配方页面获取数据...";
        QJsonObject recipeData = m_recipePage->getRecipeDataForReport();
        qDebug() << "配方数据:" << recipeData;
        m_demoGenerator->generateDemoReportFromRecipe(filePath, recipeData);
    } else {
        qDebug() << "警告：配方页面指针为空，使用默认模拟数据";
        // 否则使用默认模拟数据
        m_demoGenerator->generateDemoReport(filePath);
    }
}

void ReportPage::onDemoReportGenerated(bool success, const QString& filePath)
{
    // 恢复按钮状态
    m_printDemoBtn->setEnabled(true);
    m_printDemoBtn->setText("打印Demo报告");
    
    if (success) {
        QMessageBox::StandardButton reply = QMessageBox::information(
            this, 
            "生成成功", 
            QString("Demo报告已生成！\n\n文件路径：%1\n\n是否打开文件所在目录？").arg(filePath),
            QMessageBox::Yes | QMessageBox::No
        );
        
        if (reply == QMessageBox::Yes) {
            QDesktopServices::openUrl(QUrl::fromLocalFile(m_currentOutputDir));
        }
    } else {
        QMessageBox::warning(this, "生成失败", "Demo报告生成失败，请检查日志。");
    }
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
        /* 整体背景设为白色 */
        QWidget {
            background-color: #FFFFFF;
        }
        QGroupBox {
            font-weight: bold;
            border: 1px solid #858585;
            border-radius: 6px;
            margin-top: 10px;
            padding-top: 15px;
            background-color: #F5F7FA;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top left;
            padding: 0 5px;
            left: 10px; 
            color: #858585;
        }
        QTabWidget#ReportPageTabs { background-color: transparent; border: none; }
        QTabWidget#ReportPageTabs::pane { border: 1px solid #ccc; background-color: #FFFFFF; border-radius: 6px; }
        QTabBar::tab { background-color: #f0f0f0; color: #333; padding: 10px 20px; margin-right: 2px; border-top-left-radius: 6px; border-top-right-radius: 6px; font-size: 14px; font-weight: bold; border: 1px solid #ccc; border-bottom: none; }
        QTabBar::tab:hover { background-color: #e0e0e0; }
        QTabBar::tab:selected { background-color: #FFFFFF; color: #3A96A8; border-bottom: 1px solid #FFFFFF; margin-bottom: -1px; }
        QLabel { font-size: 14px; background-color: transparent; }
        QPushButton { padding: 8px 16px; border: 1px solid #ccc; border-radius: 4px; font-size: 14px; background-color: #52C41A; color: white; font-weight: bold; }
        QPushButton:hover { background-color: #73D13D; border-color: #52C41A; }
        QPushButton:pressed { background-color: #389E0D; }
        QPushButton#DemoButton { background-color: #1890FF; border-color: #1890FF; }
        QPushButton#DemoButton:hover { background-color: #40A9FF; border-color: #40A9FF; }
        QPushButton#DemoButton:pressed { background-color: #096DD9; }
        QTableWidget { background-color: #FFFFFF; }
        QScrollBar:vertical { border: none; background-color: #f0f0f0; width: 12px; border-radius: 6px; margin: 0; }
        QScrollBar::handle:vertical { background-color: #ccc; border-radius: 6px; min-height: 30px; }
        QScrollBar::handle:vertical:hover { background-color: #999; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { border: none; background: none; height: 0px; }
        QScrollBar:horizontal { border: none; background-color: #f0f0f0; height: 12px; border-radius: 6px; margin: 0; }
        QScrollBar::handle:horizontal { background-color: #ccc; border-radius: 6px; min-width: 30px; }
        QScrollBar::handle:horizontal:hover { background-color: #999; }
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { border: none; background: none; width: 0px; }
    )");
}
