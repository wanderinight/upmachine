#pragma once

#include <QWidget>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QFileInfo>

// 前向声明，避免头文件包含问题
class QPdfDocument;

class PdfMultiPagView : public QWidget
{
    Q_OBJECT

public:
    explicit PdfMultiPagView(QWidget* parent = nullptr);
    ~PdfMultiPagView();

    // 加载PDF文件
    bool loadPdf(const QString& filePath);
    
    // 清除当前显示的PDF
    void clearPdf();
    
    // 获取当前PDF文件路径
    QString getCurrentFilePath() const { return m_filePath; }
    
    // 获取PDF页数
    int getPageCount() const;

private:
    void setupUI();
    void renderPdfPages();
    QPixmap renderPage(int pageIndex, qreal scale = 1.0);
    
    QScrollArea* m_scrollArea;
    QWidget* m_contentWidget;
    QVBoxLayout* m_contentLayout;
    
    QPdfDocument* m_pdfDocument;
    QString m_filePath;
    
    // 页面渲染参数
    qreal m_scaleFactor;
    int m_pageSpacing;
};

