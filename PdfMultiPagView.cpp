#include "PdfMultiPagView.h"
#include <QDebug>
#include <QMessageBox>
#include <QFrame>
#include <QPainter>

// 在实现文件中包含PDF模块头文件
// Qt 6 中PDF模块的头文件路径
#include <QtPdf/QPdfDocument>

PdfMultiPagView::PdfMultiPagView(QWidget* parent)
    : QWidget(parent)
    , m_pdfDocument(nullptr)
    , m_scaleFactor(1.0)
    , m_pageSpacing(20)
{
    setupUI();
}

PdfMultiPagView::~PdfMultiPagView()
{
    if (m_pdfDocument) {
        m_pdfDocument->deleteLater();
    }
}

void PdfMultiPagView::setupUI()
{
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // 创建滚动区域
    m_scrollArea = new QScrollArea(this);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    m_scrollArea->setAlignment(Qt::AlignCenter);
    m_scrollArea->setStyleSheet(
        "QScrollArea {"
        "    background-color: #E5E5E5;"
        "    border: none;"
        "}"
    );

    // 创建内容容器
    m_contentWidget = new QWidget();
    m_contentWidget->setStyleSheet("background-color: #E5E5E5;");
    m_contentLayout = new QVBoxLayout(m_contentWidget);
    m_contentLayout->setContentsMargins(20, 20, 20, 20);
    m_contentLayout->setSpacing(m_pageSpacing);
    m_contentLayout->setAlignment(Qt::AlignTop | Qt::AlignHCenter);

    m_scrollArea->setWidget(m_contentWidget);
    mainLayout->addWidget(m_scrollArea);

    // 初始化显示提示信息
    QLabel* placeholderLabel = new QLabel("请选择PDF文件进行预览", m_contentWidget);
    placeholderLabel->setAlignment(Qt::AlignCenter);
    placeholderLabel->setStyleSheet(
        "QLabel {"
        "    font-size: 18px;"
        "    color: #999999;"
        "    padding: 100px;"
        "    background-color: #FFFFFF;"
        "    border: 2px dashed #CCCCCC;"
        "    border-radius: 8px;"
        "}"
    );
    m_contentLayout->addWidget(placeholderLabel);
}

bool PdfMultiPagView::loadPdf(const QString& filePath)
{
    // 清除之前的PDF
    clearPdf();

    if (filePath.isEmpty() || !QFileInfo::exists(filePath)) {
        qDebug() << "PDF文件路径无效:" << filePath;
        return false;
    }

    // 创建PDF文档对象
    if (!m_pdfDocument) {
        m_pdfDocument = new QPdfDocument(this);
    }

    // 加载PDF文件
    QPdfDocument::Error error = m_pdfDocument->load(filePath);
    if (error != QPdfDocument::Error::None) {
        qDebug() << "加载PDF失败:" << error;
        QMessageBox::warning(this, "错误", QString("无法加载PDF文件:\n%1").arg(filePath));
        return false;
    }

    m_filePath = filePath;
    qDebug() << "PDF加载成功，页数:" << m_pdfDocument->pageCount();

    // 渲染PDF页面
    renderPdfPages();

    return true;
}

void PdfMultiPagView::clearPdf()
{
    // 清除所有页面标签
    QLayoutItem* item;
    while ((item = m_contentLayout->takeAt(0)) != nullptr) {
        if (item->widget()) {
            item->widget()->deleteLater();
        }
        delete item;
    }

    // 清除PDF文档
    if (m_pdfDocument) {
        m_pdfDocument->close();
    }
    m_filePath.clear();
}

int PdfMultiPagView::getPageCount() const
{
    if (m_pdfDocument) {
        return m_pdfDocument->pageCount();
    }
    return 0;
}

void PdfMultiPagView::renderPdfPages()
{
    if (!m_pdfDocument || m_pdfDocument->pageCount() == 0) {
        return;
    }

    int pageCount = m_pdfDocument->pageCount();
    qDebug() << "开始渲染PDF页面，共" << pageCount << "页";

    // 为每一页创建标签并渲染
    for (int i = 0; i < pageCount; ++i) {
        QPixmap pagePixmap = renderPage(i, m_scaleFactor);
        
        QLabel* pageLabel = new QLabel(m_contentWidget);
        pageLabel->setPixmap(pagePixmap);
        pageLabel->setAlignment(Qt::AlignCenter);
        pageLabel->setStyleSheet(
            "QLabel {"
            "    background-color: #FFFFFF;"
            "    border: 1px solid #CCCCCC;"
            "    border-radius: 4px;"
            "    padding: 10px;"
            "}"
        );
        pageLabel->setScaledContents(false);

        // 添加页码标签
        QLabel* pageNumberLabel = new QLabel(QString("第 %1 页 / 共 %2 页").arg(i + 1).arg(pageCount), m_contentWidget);
        pageNumberLabel->setAlignment(Qt::AlignCenter);
        pageNumberLabel->setStyleSheet(
            "QLabel {"
            "    font-size: 12px;"
            "    color: #666666;"
            "    padding: 5px;"
            "    background-color: transparent;"
            "}"
        );

        // 创建页面容器
        QWidget* pageContainer = new QWidget(m_contentWidget);
        QVBoxLayout* containerLayout = new QVBoxLayout(pageContainer);
        containerLayout->setContentsMargins(0, 0, 0, 0);
        containerLayout->setSpacing(5);
        containerLayout->addWidget(pageNumberLabel);
        containerLayout->addWidget(pageLabel);

        m_contentLayout->addWidget(pageContainer);
    }

    m_contentLayout->addStretch();
    m_contentWidget->adjustSize();
}

QPixmap PdfMultiPagView::renderPage(int pageIndex, qreal scale)
{
    if (!m_pdfDocument || pageIndex < 0 || pageIndex >= m_pdfDocument->pageCount()) {
        return QPixmap();
    }

    // 获取页面尺寸（以点为单位）
    QSizeF pageSize = m_pdfDocument->pagePointSize(pageIndex);
    if (pageSize.isEmpty()) {
        qDebug() << "页面" << pageIndex << "尺寸无效";
        return QPixmap();
    }
    
    // 计算渲染尺寸（考虑缩放因子，并转换为像素）
    // 假设72 DPI，1点 = 1/72英寸
    qreal dpi = 150.0; // 使用150 DPI以获得较好的显示质量
    QSize renderSize = (pageSize * scale * dpi / 72.0).toSize();

    // 使用 QPdfDocument::render() 方法渲染页面，返回 QImage
    QImage image = m_pdfDocument->render(pageIndex, renderSize);
    
    if (image.isNull()) {
        qDebug() << "页面" << pageIndex << "渲染失败";
        return QPixmap();
    }

    // 将 QImage 转换为 QPixmap
    return QPixmap::fromImage(image);
}

