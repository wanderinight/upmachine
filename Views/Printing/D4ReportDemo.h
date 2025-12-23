#pragma once

#include "D4ReportPrinter.h"

/**
 * @brief D4报告演示类
 * 提供模拟数据用于测试PDF生成功能
 */
class D4ReportDemo
{
public:
    // 使用模拟数据生成PDF报告
    static bool generateDemoReport(const QString& outputPath);
    
private:
    static D4ReportPrinter::ReportInfo createDemoReportInfo();
    static D4ReportPrinter::RecipeData createDemoRecipeData();
    static QList<D4ReportPrinter::ProductionLogRecord> createDemoProductionLogs();
    static QList<D4ReportPrinter::ResultLogData> createDemoResultLogs();
    static D4ReportPrinter::ResultSummary createDemoResultSummary();
    static QList<D4ReportPrinter::ChangeRecord> createDemoChangeLogs();
};
