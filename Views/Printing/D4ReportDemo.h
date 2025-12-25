#pragma once

#include "D4ReportPrinter.h"
#include <QObject>
#include <QJsonObject>

class DatabaseManager;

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
    
    // 设置数据库管理器（用于从数据库获取真实数据）
    void setDatabaseManager(DatabaseManager* dbManager);
    
    // 使用模拟数据生成PDF报告（异步）
    void generateDemoReport(const QString& outputPath);
    
    // 使用配方页面的真实数据生成PDF报告（异步）
    void generateDemoReportFromRecipe(const QString& outputPath, const QJsonObject& recipeData);

signals:
    void reportGenerated(bool success, const QString& filePath);

private:
    D4ReportPrinter::ReportInfo createDemoReportInfo(const QJsonObject& recipeData = QJsonObject());
    D4ReportPrinter::RecipeData createDemoRecipeData(const QJsonObject& recipeData = QJsonObject());
    QList<D4ReportPrinter::ProductionLogRecord> createProductionLogs();
    QList<D4ReportPrinter::ProductionLogRecord> createDemoProductionLogs();
    QList<D4ReportPrinter::ResultLogData> createDemoResultLogs();
    D4ReportPrinter::ResultSummary createDemoResultSummary();
    QList<D4ReportPrinter::ChangeRecord> createDemoChangeLogs();

private:
    D4ReportPrinter* m_printer;
    DatabaseManager* m_dbManager;
};
