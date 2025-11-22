#pragma once

#include <QWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QScrollArea>
#include <QTextEdit>
#include <QGraphicsView>
#include <QGraphicsScene>

class PrintPage : public QWidget
{
    Q_OBJECT

public:
    explicit PrintPage(QWidget* parent = nullptr);
    ~PrintPage();

private slots:
    void onAutoMeasureStart();
    void onAutoMeasureEnd();
    void onPreview();
    void onPrint();

private:
    void setupUI();
    void initStyle();
    
    // UI Components
    QPushButton* m_autoMeasureStartBtn;
    QPushButton* m_autoMeasureEndBtn;
    QPushButton* m_previewBtn;
    QPushButton* m_printBtn;
    
    // PDF Preview Area
    QScrollArea* m_previewArea;
    QWidget* m_previewWidget;
    QLabel* m_previewLabel;
    
    // Helper methods
    void updatePreview();
};

