#pragma once

#include <QObject>
#include <QString>
#include <QList>

class QWebEnginePage;

/**
 * @brief D4批次报告打印器
 * 使用QWebEngine渲染HTML并打印为PDF
 */
class D4ReportPrinter : public QObject
{
    Q_OBJECT

public:
    explicit D4ReportPrinter(QObject* parent = nullptr);
    ~D4ReportPrinter();

    // 报告基本信息
    struct ReportInfo {
        QString machineNo;
        QString productName;
        QString batchNo;
        QString operatorName;
        QString date;
        QString pressNo;
    };

    // 配方数据
    struct RecipeData {
        QString recipeName;
        QString tabletType;
        int samplingInterval;
        
        double weightStd, weightUpperTol, weightLowerTol, weightUpperLimit, weightLowerLimit;
        int weightSampleCount;
        
        double thicknessStd, thicknessUpperTol, thicknessLowerTol, thicknessUpperLimit, thicknessLowerLimit;
        int thicknessSampleCount;
        
        double diameterStd, diameterUpperTol, diameterLowerTol, diameterUpperLimit, diameterLowerLimit;
        int diameterSampleCount;
        
        double hardnessStd, hardnessUpperTol, hardnessLowerTol, hardnessUpperLimit, hardnessLowerLimit;
        int hardnessSampleCount;
        
        bool enableSampling;
        int samplingCount;
        int samplingCupNo;
    };

    // 生产日志记录
    struct ProductionLogRecord {
        QString time;           // 时间（HH:mm:ss 格式）
        QString mode;           // 模式（手动/自动）
        double weight;
        double thickness;
        double diameter;
        double hardness;
        bool isStatRow;         // 是否是统计行
        QString statType;       // 统计类型（最小值/最大值/平均值）
        QString date;           // 日期（yyyy-MM-dd 格式，用于分组）
        bool isDateHeader;      // 是否是日期分组标题行
    };

    // 结果日志数据
    struct ResultLogData {
        QString startTime;
        double weightNominal, weightAvg, weightMax, weightMin;
        int weightCount, weightT2Plus, weightT1Plus, weightT1Minus, weightT2Minus;
        double thicknessNominal, thicknessAvg, thicknessMax, thicknessMin;
        int thicknessCount;
        double diameterNominal, diameterAvg, diameterMax, diameterMin;
        int diameterCount;
        double hardnessNominal, hardnessAvg, hardnessMax, hardnessMin;
        int hardnessCount;
    };

    // 结果汇总
    struct ResultSummary {
        QString autoStartTime;
        QString autoStopTime;
        int totalTablets;
        int weightMeasured, weightFailed;
        int thicknessMeasured, thicknessFailed;
        int diameterMeasured, diameterFailed;
        int hardnessMeasured, hardnessFailed;
    };

    // 更改记录
    struct ChangeRecord {
        QString time;
        QString type;
        QString detail;
    };

    void setReportInfo(const ReportInfo& info);
    void setRecipeData(const RecipeData& data);
    void setProductionLogs(const QList<ProductionLogRecord>& logs);
    void setResultLogs(const QList<ResultLogData>& logs);
    void setResultSummary(const ResultSummary& summary);
    void setChangeLogs(const QList<ChangeRecord>& logs);

    // 生成PDF（异步）
    void printToPdf(const QString& filePath);
    
    // 获取生成的HTML（用于调试）
    QString generateHtml();

signals:
    void pdfGenerated(bool success, const QString& filePath);

private:
    QString generatePageHeader(const QString& reportType, int pageNum);
    QString generateTocPage();
    QString generateRecipePage();
    QString generateProductionLogPages();
    QString generateResultLogPage();
    QString generateChangeLogPages();
    QString getLogoBase64();
    QString formatDouble(double value, int precision = 1);
    QString getCssStyles();

private:
    ReportInfo m_reportInfo;
    RecipeData m_recipeData;
    QList<ProductionLogRecord> m_productionLogs;
    QList<ResultLogData> m_resultLogs;
    ResultSummary m_resultSummary;
    QList<ChangeRecord> m_changeLogs;
    
    QString m_logoPath;
    QWebEnginePage* m_webPage;
    QString m_outputPath;
};
