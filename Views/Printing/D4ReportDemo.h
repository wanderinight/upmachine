#pragma once

#include "D4ReportPrinter.h"
#include <QObject>

/**
 * @brief D4报告演示类
 * 提供模拟数据用于测试PDF生成功能
 */
class D4ReportDemo : public QObject
{
    Q_OBJECT

public:
    explicit D4ReportDemo(QObject* parent = nullptr);
    ~D4ReportDemo();
    
    // 使用模拟数据生成PDF报告（异步）
    void generateDemoReport(const QString& outputPath);

signals:
    void reportGenerated(bool success, const QString& filePath);

private:
    D4ReportPrinter::ReportInfo createDemoReportInfo();
    D4ReportPrinter::RecipeData createDemoRecipeData();
    QList<D4ReportPrinter::ProductionLogRecord> createDemoProductionLogs();
    QList<D4ReportPrinter::ResultLogData> createDemoResultLogs();
    D4ReportPrinter::ResultSummary createDemoResultSummary();
    QList<D4ReportPrinter::ChangeRecord> createDemoChangeLogs();

private:
    D4ReportPrinter* m_printer;
};
