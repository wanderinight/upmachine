#pragma once

#include <QObject>
#include <QString>
#include <QVariantMap>
#include <QList>

class QTextDocument;
class QPrinter;

/**
 * @brief D4批次报告打印器
 * 使用QTextDocument + HTML模板生成PDF报告
 * 报告包含：目录、配方、生产日志、结果日志、更改记录
 */
class D4ReportPrinter : public QObject
{
    Q_OBJECT

public:
    explicit D4ReportPrinter(QObject* parent = nullptr);
    ~D4ReportPrinter();

    // 报告基本信息
    struct ReportInfo {
        QString reportType;      // 报告类型（目录/配方/生产日志/结果日志/更改记录）
        QString machineNo;       // 机器号
        QString productName;     // 产品名称
        QString batchNo;         // 批号
        QString operatorName;    // 操作人员姓名
        QString date;            // 日期
        QString pressNo;         // 压片机号
    };

    // 配方数据
    struct RecipeData {
        QString recipeName;      // 配方名称
        QString tabletType;      // 片型
        int samplingInterval;    // 自动取样间隔(分钟)
        
        double weightStd;        // 标准片重
        double weightUpperTol;   // 片重允许上偏差
        double weightLowerTol;   // 片重允许下偏差
        double weightUpperLimit; // 片重不合格上限
        double weightLowerLimit; // 片重不合格下限
        int weightSampleCount;   // 片重测量片数
        
        double thicknessStd;
        double thicknessUpperTol;
        double thicknessLowerTol;
        double thicknessUpperLimit;
        double thicknessLowerLimit;
        int thicknessSampleCount;
        
        double diameterStd;
        double diameterUpperTol;
        double diameterLowerTol;
        double diameterUpperLimit;
        double diameterLowerLimit;
        int diameterSampleCount;
        
        double hardnessStd;
        double hardnessUpperTol;
        double hardnessLowerTol;
        double hardnessUpperLimit;
        double hardnessLowerLimit;
        int hardnessSampleCount;
        
        bool enableSampling;     // 是否留样
        int samplingCount;       // 留样片数
    };

    // 生产日志记录
    struct ProductionLogRecord {
        QString time;            // 时间
        QString mode;            // 模式（手动/自动）
        double weight;           // 重量 (mg)，-1表示无数据
        double thickness;        // 厚度 (mm)
        double diameter;         // 直径 (mm)
        double hardness;         // 硬度 (N)
        bool isStatRow;          // 是否为统计行（最小值/最大值/平均值）
        QString statType;        // 统计类型
    };

    // 结果日志数据
    struct ResultLogData {
        QString startTime;
        double weightNominal, weightAvg, weightMax, weightMin;
        int weightCount, weightT2Plus, weightT1Plus, weightT1Minus, weightT2Minus;
        double thicknessNominal, thicknessAvg, thicknessMax, thicknessMin;
        int thicknessCount, thicknessT2Plus, thicknessT1Plus, thicknessT1Minus, thicknessT2Minus;
        double diameterNominal, diameterAvg, diameterMax, diameterMin;
        int diameterCount, diameterT2Plus, diameterT1Plus, diameterT1Minus, diameterT2Minus;
        double hardnessNominal, hardnessAvg, hardnessMax, hardnessMin;
        int hardnessCount, hardnessT2Plus, hardnessT1Plus, hardnessT1Minus, hardnessT2Minus;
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

    // 设置报告信息
    void setReportInfo(const ReportInfo& info);
    void setRecipeData(const RecipeData& data);
    void setProductionLogs(const QList<ProductionLogRecord>& logs);
    void setResultLogs(const QList<ResultLogData>& logs);
    void setResultSummary(const ResultSummary& summary);
    void setChangeLogs(const QList<ChangeRecord>& logs);

    // 生成并打印PDF
    bool printToPdf(const QString& filePath);
    
    // 预览HTML（用于调试）
    QString generateHtml();

private:
    QString generatePageHeader(const QString& reportType);
    QString generateTocPage();
    QString generateRecipePage();
    QString generateProductionLogPage();
    QString generateResultLogPage();
    QString generateChangeLogPage();
    
    QString formatDouble(double value, int precision = 1);
    QString getLogoBase64();

private:
    ReportInfo m_reportInfo;
    RecipeData m_recipeData;
    QList<ProductionLogRecord> m_productionLogs;
    QList<ResultLogData> m_resultLogs;
    ResultSummary m_resultSummary;
    QList<ChangeRecord> m_changeLogs;
    
    QString m_logoPath;
};
