#include "PrintPage.h"
#include "PdfMultiPagView.h"
#include <QDebug>
#include <QMessageBox>
#include <QFileDialog>
#include <QDateTime>
#include <QFrame>
#include <QtPrintSupport/QPrinter>
#include <QtPrintSupport/QPrintDialog>

PrintPage::PrintPage(QWidget* parent)
    : QWidget(parent)
{
    setupUI();
    initStyle();
}

PrintPage::~PrintPage()
{
}

void PrintPage::setupUI()
{
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(24, 24, 24, 24);
    mainLayout->setSpacing(20);

    // 标题区域
    QLabel* titleLabel = new QLabel("打印管理", this);
    titleLabel->setObjectName("PageTitle");
    mainLayout->addWidget(titleLabel);

    // 按钮区域
    QWidget* buttonWidget = new QWidget(this);
    buttonWidget->setObjectName("ButtonWidget");
    QHBoxLayout* buttonLayout = new QHBoxLayout(buttonWidget);
    buttonLayout->setContentsMargins(20, 16, 20, 16);
    buttonLayout->setSpacing(16);

    m_autoMeasureStartBtn = new QPushButton("▶ 自动测量开始", buttonWidget);
    m_autoMeasureStartBtn->setObjectName("AutoMeasureStartButton");
    m_autoMeasureStartBtn->setFixedSize(160, 50);
    m_autoMeasureStartBtn->setCursor(Qt::PointingHandCursor);
    buttonLayout->addWidget(m_autoMeasureStartBtn);

    m_autoMeasureEndBtn = new QPushButton("⏹ 自动测量结束", buttonWidget);
    m_autoMeasureEndBtn->setObjectName("AutoMeasureEndButton");
    m_autoMeasureEndBtn->setFixedSize(160, 50);
    m_autoMeasureEndBtn->setCursor(Qt::PointingHandCursor);
    m_autoMeasureEndBtn->setEnabled(false);
    buttonLayout->addWidget(m_autoMeasureEndBtn);

    buttonLayout->addStretch();

    m_previewBtn = new QPushButton("👁 预览", buttonWidget);
    m_previewBtn->setObjectName("PreviewButton");
    m_previewBtn->setFixedSize(120, 50);
    m_previewBtn->setCursor(Qt::PointingHandCursor);
    buttonLayout->addWidget(m_previewBtn);

    m_printBtn = new QPushButton("🖨 打印", buttonWidget);
    m_printBtn->setObjectName("PrintButton");
    m_printBtn->setFixedSize(120, 50);
    m_printBtn->setCursor(Qt::PointingHandCursor);
    buttonLayout->addWidget(m_printBtn);

    mainLayout->addWidget(buttonWidget);

    // PDF预览区域 - 使用PdfMultiPagView
    m_pdfView = new PdfMultiPagView(this);
    m_pdfView->setObjectName("PreviewArea");
    m_pdfView->setMinimumHeight(400);
    mainLayout->addWidget(m_pdfView, 1); // 设置拉伸因子为1，占据剩余空间

    // 连接信号
    connect(m_autoMeasureStartBtn, &QPushButton::clicked, this, &PrintPage::onAutoMeasureStart);
    connect(m_autoMeasureEndBtn, &QPushButton::clicked, this, &PrintPage::onAutoMeasureEnd);
    connect(m_previewBtn, &QPushButton::clicked, this, &PrintPage::onPreview);
    connect(m_printBtn, &QPushButton::clicked, this, &PrintPage::onPrint);
}

void PrintPage::onAutoMeasureStart()
{
    qDebug() << "自动测量开始";
    m_autoMeasureStartBtn->setEnabled(false);
    m_autoMeasureEndBtn->setEnabled(true);
    
    // TODO: 实现自动测量开始逻辑
    QMessageBox::information(this, "提示", "自动测量已开始");
}

void PrintPage::onAutoMeasureEnd()
{
    qDebug() << "自动测量结束";
    m_autoMeasureStartBtn->setEnabled(true);
    m_autoMeasureEndBtn->setEnabled(false);
    
    // TODO: 实现自动测量结束逻辑
    QMessageBox::information(this, "提示", "自动测量已结束");
}

void PrintPage::onPreview()
{
    qDebug() << "预览PDF";
    
    // 打开文件对话框选择PDF文件
    QString filePath = QFileDialog::getOpenFileName(
        this,
        "选择PDF文件",
        "",
        "PDF文件 (*.pdf);;所有文件 (*.*)"
    );
    
    if (filePath.isEmpty()) {
        qDebug() << "用户取消了文件选择";
        return;
    }
    
    qDebug() << "选择的PDF文件:" << filePath;
    
    // 加载PDF到预览视图
    if (m_pdfView->loadPdf(filePath)) {
        qDebug() << "PDF加载成功，页数:" << m_pdfView->getPageCount();
        QMessageBox::information(this, "成功", 
            QString("PDF文件加载成功！\n文件: %1\n页数: %2")
                .arg(QFileInfo(filePath).fileName())
                .arg(m_pdfView->getPageCount()));
    } else {
        qDebug() << "PDF加载失败";
        QMessageBox::warning(this, "错误", "无法加载PDF文件，请检查文件是否有效。");
    }
}

void PrintPage::onPrint()
{
    qDebug() << "打印";
    
    // TODO: 实现打印逻辑
    QPrinter printer;
    QPrintDialog dialog(&printer, this);
    dialog.setWindowTitle("打印文档");
    
    if (dialog.exec() == QDialog::Accepted) {
        // 执行打印
        QMessageBox::information(this, "提示", "打印任务已发送到打印机");
    }
}

void PrintPage::updatePreview()
{
    // 更新预览区域显示（如果需要）
    if (m_pdfView) {
        m_pdfView->update();
    }
}

void PrintPage::initStyle()
{
    setStyleSheet(R"(
        /* ==================== 全局样式 ==================== */
        QWidget {
            font-family: "Microsoft YaHei UI", "Segoe UI", Arial, sans-serif;
            background-color: #FFFFFF;
        }
        
        /* ==================== 页面标题 ==================== */
        QLabel#PageTitle {
            font-size: 24px;
            font-weight: bold;
            color: #1A1A1A;
            padding: 8px 0;
            background-color: transparent;
        }
        
        /* ==================== 按钮容器 ==================== */
        QWidget#ButtonWidget {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #FFFFFF, stop:1 #F8F9FA);
            border: 1px solid #E0E0E0;
            border-radius: 10px;
        }
        
        /* ==================== 自动测量开始按钮 ==================== */
        QPushButton#AutoMeasureStartButton {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #52C41A, stop:1 #389E0D);
            color: #FFFFFF;
            border: none;
            border-radius: 8px;
            font-size: 15px;
            font-weight: 600;
        }
        
        QPushButton#AutoMeasureStartButton:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #73D13D, stop:1 #52C41A);
        }
        
        QPushButton#AutoMeasureStartButton:pressed {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #389E0D, stop:1 #237804);
        }
        
        QPushButton#AutoMeasureStartButton:disabled {
            background: #D9D9D9;
            color: #8C8C8C;
        }
        
        /* ==================== 自动测量结束按钮 ==================== */
        QPushButton#AutoMeasureEndButton {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #FF4D4F, stop:1 #CF1322);
            color: #FFFFFF;
            border: none;
            border-radius: 8px;
            font-size: 15px;
            font-weight: 600;
        }
        
        QPushButton#AutoMeasureEndButton:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #FF7875, stop:1 #FF4D4F);
        }
        
        QPushButton#AutoMeasureEndButton:pressed {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #CF1322, stop:1 #A8071A);
        }
        
        QPushButton#AutoMeasureEndButton:disabled {
            background: #D9D9D9;
            color: #8C8C8C;
        }
        
        /* ==================== 预览按钮 ==================== */
        QPushButton#PreviewButton {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #1890FF, stop:1 #096DD9);
            color: #FFFFFF;
            border: none;
            border-radius: 8px;
            font-size: 15px;
            font-weight: 600;
        }
        
        QPushButton#PreviewButton:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #40A9FF, stop:1 #1890FF);
        }
        
        QPushButton#PreviewButton:pressed {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #096DD9, stop:1 #0050B3);
        }
        
        /* ==================== 打印按钮 ==================== */
        QPushButton#PrintButton {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #722ED1, stop:1 #531DAB);
            color: #FFFFFF;
            border: none;
            border-radius: 8px;
            font-size: 15px;
            font-weight: 600;
        }
        
        QPushButton#PrintButton:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #9254DE, stop:1 #722ED1);
        }
        
        QPushButton#PrintButton:pressed {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #531DAB, stop:1 #391085);
        }
        
        /* ==================== 预览区域 ==================== */
        QWidget#PreviewArea {
            border: 2px solid #D9D9D9;
            border-radius: 10px;
            background-color: #FAFAFA;
        }
        
        /* ==================== 滚动条样式 ==================== */
        QScrollBar:vertical {
            border: none;
            background-color: #F5F5F5;
            width: 12px;
            border-radius: 6px;
            margin: 2px;
        }
        
        QScrollBar::handle:vertical {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                stop:0 #BFBFBF, stop:1 #8C8C8C);
            border-radius: 6px;
            min-height: 30px;
        }
        
        QScrollBar::handle:vertical:hover {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                stop:0 #40A9FF, stop:1 #1890FF);
        }
        
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            border: none;
            background: none;
            height: 0px;
        }
        
        QScrollBar:horizontal {
            border: none;
            background-color: #F5F5F5;
            height: 12px;
            border-radius: 6px;
            margin: 2px;
        }
        
        QScrollBar::handle:horizontal {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #BFBFBF, stop:1 #8C8C8C);
            border-radius: 6px;
            min-width: 30px;
        }
        
        QScrollBar::handle:horizontal:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #40A9FF, stop:1 #1890FF);
        }
        
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
            border: none;
            background: none;
            width: 0px;
        }
    )");
}

