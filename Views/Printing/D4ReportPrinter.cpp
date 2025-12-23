#include "D4ReportPrinter.h"
#include <QTextDocument>
#include <QPrinter>
#include <QFile>
#include <QDebug>
#include <QCoreApplication>
#include <QBuffer>
#include <QImage>

D4ReportPrinter::D4ReportPrinter(QObject* parent)
    : QObject(parent)
{
    m_logoPath = QCoreApplication::applicationDirPath() + "/resourses/images/DT-STAR_LOGO.png";
}

D4ReportPrinter::~D4ReportPrinter()
{
}

void D4ReportPrinter::setReportInfo(const ReportInfo& info)
{
    m_reportInfo = info;
}

void D4ReportPrinter::setRecipeData(const RecipeData& data)
{
    m_recipeData = data;
}

void D4ReportPrinter::setProductionLogs(const QList<ProductionLogRecord>& logs)
{
    m_productionLogs = logs;
}

void D4ReportPrinter::setResultLogs(const QList<ResultLogData>& logs)
{
    m_resultLogs = logs;
}

void D4ReportPrinter::setResultSummary(const ResultSummary& summary)
{
    m_resultSummary = summary;
}

void D4ReportPrinter::setChangeLogs(const QList<ChangeRecord>& logs)
{
    m_changeLogs = logs;
}

QString D4ReportPrinter::getLogoBase64()
{
    QImage image(m_logoPath);
    if (image.isNull()) {
        qWarning() << "Failed to load logo image:" << m_logoPath;
        return QString();
    }
    
    QByteArray byteArray;
    QBuffer buffer(&byteArray);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, "PNG");
    
    return QString::fromLatin1(byteArray.toBase64());
}

QString D4ReportPrinter::formatDouble(double value, int precision)
{
    if (value < 0) return QString();
    return QString::number(value, 'f', precision);
}

QString D4ReportPrinter::generatePageHeader(const QString& reportType)
{
    QString logoBase64 = getLogoBase64();
    QString logoHtml = logoBase64.isEmpty() 
        ? "<span style='color:#008B8B;font-weight:bold;'>DT-STAR</span>"
        : QString("<img src='data:image/png;base64,%1' height='40'/>").arg(logoBase64);
    
    return QString(R"(
        <table style="width:100%;border-collapse:collapse;border:1px solid #000;margin-bottom:15px;">
            <tr>
                <td style="border:1px solid #000;padding:4px 8px;width:25%;font-weight:bold;">%1</td>
                <td style="border:1px solid #000;padding:4px 8px;width:25%;">机器号：%2</td>
                <td style="border:1px solid #000;padding:4px 8px;width:25%;text-align:center;color:#666;" rowspan="3">客户 LOGO</td>
                <td style="border:1px solid #000;padding:4px 8px;width:25%;text-align:right;" rowspan="3">%3</td>
            </tr>
            <tr>
                <td style="border:1px solid #000;padding:4px 8px;">产品名称：%4</td>
                <td style="border:1px solid #000;padding:4px 8px;">批号：%5</td>
            </tr>
            <tr>
                <td style="border:1px solid #000;padding:4px 8px;">操作人员姓名：%6</td>
                <td style="border:1px solid #000;padding:4px 8px;">日期：%7</td>
            </tr>
        </table>
    )").arg(reportType)
       .arg(m_reportInfo.machineNo)
       .arg(logoHtml)
       .arg(m_reportInfo.productName)
       .arg(m_reportInfo.batchNo)
       .arg(m_reportInfo.operatorName)
       .arg(m_reportInfo.date);
}

QString D4ReportPrinter::generateTocPage()
{
    QString html = generatePageHeader("目录");
    
    html += R"(
        <div style="font-size:18px;font-weight:bold;margin:20px 0 15px 0;">目录</div>
        <table style="width:100%;border-collapse:collapse;">
            <tr>
                <td style="padding:12px 0;font-size:14px;width:15%;">配方</td>
                <td style="border-bottom:1px dotted #000;"></td>
                <td style="padding:12px 0;font-size:14px;width:5%;text-align:right;">2</td>
            </tr>
            <tr>
                <td style="padding:12px 0;font-size:14px;">生产日志</td>
                <td style="border-bottom:1px dotted #000;"></td>
                <td style="padding:12px 0;font-size:14px;text-align:right;">3</td>
            </tr>
            <tr>
                <td style="padding:12px 0;font-size:14px;">结果日志</td>
                <td style="border-bottom:1px dotted #000;"></td>
                <td style="padding:12px 0;font-size:14px;text-align:right;">5</td>
            </tr>
            <tr>
                <td style="padding:12px 0;font-size:14px;">更改记录</td>
                <td style="border-bottom:1px dotted #000;"></td>
                <td style="padding:12px 0;font-size:14px;text-align:right;">6</td>
            </tr>
        </table>
    )";
    
    return html;
}

QString D4ReportPrinter::generateRecipePage()
{
    QString html = generatePageHeader("配方");
    
    html += QString(R"(
        <div style="font-size:18px;font-weight:bold;margin:20px 0 15px 0;">配方</div>
        <div style="margin:6px 0;font-size:12px;">配方名称：%1</div>
        <div style="margin:6px 0;font-size:12px;">片型：%2</div>
        <div style="margin:6px 0;font-size:12px;">自动取样间隔：%3 分钟</div>
        <div style="margin:6px 0;font-size:12px;">标准片重：%4 mg</div>
        <div style="margin:6px 0;font-size:12px;">片重允许上偏差：%5 mg</div>
        <div style="margin:6px 0;font-size:12px;">片重允许下偏差：%6 mg</div>
        <div style="margin:6px 0;font-size:12px;">片重不合格上限：%7 mg</div>
        <div style="margin:6px 0;font-size:12px;">片重不合格下限：%8 mg</div>
        <div style="margin:6px 0;font-size:12px;">片重测量片数：%9 片</div>
        <div style="margin:6px 0;font-size:12px;">标准厚度：%10 mm</div>
        <div style="margin:6px 0;font-size:12px;">厚度允许上偏差：%11 mm</div>
        <div style="margin:6px 0;font-size:12px;">厚度允许下偏差：%12 mm</div>
        <div style="margin:6px 0;font-size:12px;">厚度不合格上限：%13 mm</div>
        <div style="margin:6px 0;font-size:12px;">厚度不合格下限：%14 mm</div>
        <div style="margin:6px 0;font-size:12px;">厚度测量片数：%15 片</div>
    )").arg(m_recipeData.recipeName)
       .arg(m_recipeData.tabletType)
       .arg(m_recipeData.samplingInterval)
       .arg(formatDouble(m_recipeData.weightStd, 0))
       .arg(formatDouble(m_recipeData.weightUpperTol, 0))
       .arg(formatDouble(m_recipeData.weightLowerTol, 0))
       .arg(formatDouble(m_recipeData.weightUpperLimit, 0))
       .arg(formatDouble(m_recipeData.weightLowerLimit, 0))
       .arg(m_recipeData.weightSampleCount)
       .arg(formatDouble(m_recipeData.thicknessStd, 1))
       .arg(formatDouble(m_recipeData.thicknessUpperTol, 1))
       .arg(formatDouble(m_recipeData.thicknessLowerTol, 1))
       .arg(formatDouble(m_recipeData.thicknessUpperLimit, 1))
       .arg(formatDouble(m_recipeData.thicknessLowerLimit, 1))
       .arg(m_recipeData.thicknessSampleCount);
    
    html += QString(R"(
        <div style="margin:6px 0;font-size:12px;">标准长度或直径：%1 mm</div>
        <div style="margin:6px 0;font-size:12px;">长度或直径允许上偏差：%2 mm</div>
        <div style="margin:6px 0;font-size:12px;">长度或直径允许下偏差：%3 mm</div>
        <div style="margin:6px 0;font-size:12px;">长度或直径不合格上限：%4 mm</div>
        <div style="margin:6px 0;font-size:12px;">长度或直径不合格下限：%5 mm</div>
        <div style="margin:6px 0;font-size:12px;">长度或直径测量片数：%6 片</div>
        <div style="margin:6px 0;font-size:12px;">标准硬度：%7 N</div>
        <div style="margin:6px 0;font-size:12px;">硬度允许上偏差：%8 N</div>
        <div style="margin:6px 0;font-size:12px;">硬度允许下偏差：%9 N</div>
        <div style="margin:6px 0;font-size:12px;">硬度不合格上限：%10 N</div>
        <div style="margin:6px 0;font-size:12px;">硬度不合格下限：%11 N</div>
        <div style="margin:6px 0;font-size:12px;">硬度测量片数：%12 片</div>
        <div style="margin:6px 0;font-size:12px;">是否留样？：%13</div>
        <div style="margin:6px 0;font-size:12px;">留样片数：%14 片（留样数量≤【片重测量片数-硬度测量片数】）</div>
        <div style="margin-top:20px;font-size:11px;color:#333;">*注：如需留样，留样盒序号亦会被记录。</div>
    )").arg(formatDouble(m_recipeData.diameterStd, 0))
       .arg(formatDouble(m_recipeData.diameterUpperTol, 1))
       .arg(formatDouble(m_recipeData.diameterLowerTol, 1))
       .arg(formatDouble(m_recipeData.diameterUpperLimit, 1))
       .arg(formatDouble(m_recipeData.diameterLowerLimit, 1))
       .arg(m_recipeData.diameterSampleCount)
       .arg(formatDouble(m_recipeData.hardnessStd, 0))
       .arg(formatDouble(m_recipeData.hardnessUpperTol, 0))
       .arg(formatDouble(m_recipeData.hardnessLowerTol, 0))
       .arg(formatDouble(m_recipeData.hardnessUpperLimit, 0))
       .arg(formatDouble(m_recipeData.hardnessLowerLimit, 0))
       .arg(m_recipeData.hardnessSampleCount)
       .arg(m_recipeData.enableSampling ? "是" : "否")
       .arg(m_recipeData.samplingCount);
    
    return html;
}

QString D4ReportPrinter::generateProductionLogPage()
{
    QString html = generatePageHeader("生产日志");
    
    html += QString(R"(
        <div style="font-size:18px;font-weight:bold;margin:20px 0 15px 0;">生产日志</div>
        <div style="font-size:12px;margin-bottom:15px;">%1</div>
        <table style="width:100%;border-collapse:collapse;font-size:11px;">
            <tr>
                <th style="text-align:center;padding:6px 4px;width:12%;"></th>
                <th style="text-align:center;padding:6px 4px;width:12%;"></th>
                <th style="text-align:center;padding:6px 4px;width:15%;">重量<br/><span style="font-size:10px;color:#333;">[mg]</span></th>
                <th style="text-align:center;padding:6px 4px;width:15%;">厚度<br/><span style="font-size:10px;color:#333;">[mm]</span></th>
                <th style="text-align:center;padding:6px 4px;width:18%;">长度/直径<br/><span style="font-size:10px;color:#333;">[mm]</span></th>
                <th style="text-align:center;padding:6px 4px;width:12%;">硬度<br/><span style="font-size:10px;color:#333;">[N]</span></th>
            </tr>
            <tr>
                <th style="text-align:center;padding:4px;">时间</th>
                <th style="text-align:center;padding:4px;">模式</th>
                <th></th><th></th><th></th><th></th>
            </tr>
    )").arg(m_reportInfo.date);
    
    for (const auto& record : m_productionLogs) {
        QString weightStr = formatDouble(record.weight, 0);
        QString thicknessStr = formatDouble(record.thickness, 1);
        QString diameterStr = formatDouble(record.diameter, 1);
        QString hardnessStr = formatDouble(record.hardness, 0);
        
        // 检查是否超标（简化判断，实际应根据配方限值）
        bool weightOutOfSpec = record.weight > 0 && 
            (record.weight > m_recipeData.weightUpperTol || record.weight < m_recipeData.weightLowerTol);
        
        QString weightStyle = weightOutOfSpec ? "color:#ff0000;font-style:italic;text-decoration:underline;" : "";
        
        if (record.isStatRow) {
            html += QString(R"(
                <tr>
                    <td style="text-align:center;padding:3px 4px;">%1</td>
                    <td style="text-align:center;padding:3px 4px;">%2</td>
                    <td style="text-align:center;padding:3px 4px;">%3</td>
                    <td style="text-align:center;padding:3px 4px;">%4</td>
                    <td style="text-align:center;padding:3px 4px;">%5</td>
                    <td style="text-align:center;padding:3px 4px;">%6</td>
                </tr>
            )").arg(record.time).arg(record.statType)
               .arg(weightStr).arg(thicknessStr).arg(diameterStr).arg(hardnessStr);
        } else {
            html += QString(R"(
                <tr>
                    <td style="text-align:center;padding:3px 4px;">%1</td>
                    <td style="text-align:center;padding:3px 4px;">%2</td>
                    <td style="text-align:center;padding:3px 4px;%3">%4</td>
                    <td style="text-align:center;padding:3px 4px;">%5</td>
                    <td style="text-align:center;padding:3px 4px;">%6</td>
                    <td style="text-align:center;padding:3px 4px;">%7</td>
                </tr>
            )").arg(record.time).arg(record.mode).arg(weightStyle)
               .arg(weightStr).arg(thicknessStr).arg(diameterStr).arg(hardnessStr);
        }
    }
    
    html += "</table>";
    return html;
}

QString D4ReportPrinter::generateResultLogPage()
{
    QString html = generatePageHeader("结果日志");
    
    html += R"(<div style="font-size:18px;font-weight:bold;margin:20px 0 15px 0;">结果日志</div>)";
    
    // 生成每组结果表格
    for (const auto& result : m_resultLogs) {
        html += QString(R"(
            <table style="width:100%;border-collapse:collapse;font-size:11px;margin-bottom:20px;">
                <tr>
                    <th style="text-align:center;padding:4px 6px;width:12%%;">起始时间</th>
                    <th style="text-align:center;padding:4px 6px;width:10%%;">%1</th>
                    <th style="text-align:center;padding:4px 6px;width:10%%;">额定值</th>
                    <th style="text-align:center;padding:4px 6px;width:10%%;">平均值</th>
                    <th style="text-align:center;padding:4px 6px;width:10%%;">最大值</th>
                    <th style="text-align:center;padding:4px 6px;width:10%%;">最小值</th>
                    <th style="text-align:center;padding:4px 6px;width:10%%;">检测数量</th>
                    <th style="text-align:center;padding:4px 6px;width:7%%;">&gt;T2+</th>
                    <th style="text-align:center;padding:4px 6px;width:7%%;">&gt;T1+</th>
                    <th style="text-align:center;padding:4px 6px;width:7%%;">&lt;T1-</th>
                    <th style="text-align:center;padding:4px 6px;width:7%%;">&lt;T2-</th>
                </tr>
                <tr>
                    <td style="text-align:center;padding:4px 6px;">重量</td>
                    <td style="text-align:center;padding:4px 6px;">[mg]</td>
                    <td style="text-align:center;padding:4px 6px;">%2</td>
                    <td style="text-align:center;padding:4px 6px;">%3</td>
                    <td style="text-align:center;padding:4px 6px;">%4</td>
                    <td style="text-align:center;padding:4px 6px;">%5</td>
                    <td style="text-align:center;padding:4px 6px;">%6</td>
                    <td style="text-align:center;padding:4px 6px;">%7</td>
                    <td style="text-align:center;padding:4px 6px;">%8</td>
                    <td style="text-align:center;padding:4px 6px;">%9</td>
                    <td style="text-align:center;padding:4px 6px;">%10</td>
                </tr>
        )").arg(result.startTime)
           .arg(formatDouble(result.weightNominal, 0))
           .arg(formatDouble(result.weightAvg, 1))
           .arg(formatDouble(result.weightMax, 1))
           .arg(formatDouble(result.weightMin, 1))
           .arg(result.weightCount > 0 ? QString::number(result.weightCount) : "")
           .arg(result.weightT2Plus > 0 ? QString::number(result.weightT2Plus) : "")
           .arg(result.weightT1Plus > 0 ? QString::number(result.weightT1Plus) : "")
           .arg(result.weightT1Minus > 0 ? QString::number(result.weightT1Minus) : "")
           .arg(result.weightT2Minus > 0 ? QString::number(result.weightT2Minus) : "");
        
        // 厚度、直径、硬度行
        html += QString(R"(
                <tr>
                    <td style="text-align:center;padding:4px 6px;">厚度</td>
                    <td style="text-align:center;padding:4px 6px;">[mm]</td>
                    <td style="text-align:center;padding:4px 6px;">%1</td>
                    <td style="text-align:center;padding:4px 6px;">%2</td>
                    <td style="text-align:center;padding:4px 6px;">%3</td>
                    <td style="text-align:center;padding:4px 6px;">%4</td>
                    <td style="text-align:center;padding:4px 6px;">%5</td>
                    <td></td><td></td><td></td><td></td>
                </tr>
                <tr>
                    <td style="text-align:center;padding:4px 6px;">直径/长度</td>
                    <td style="text-align:center;padding:4px 6px;">[mm]</td>
                    <td style="text-align:center;padding:4px 6px;">%6</td>
                    <td style="text-align:center;padding:4px 6px;">%7</td>
                    <td style="text-align:center;padding:4px 6px;">%8</td>
                    <td style="text-align:center;padding:4px 6px;">%9</td>
                    <td style="text-align:center;padding:4px 6px;">%10</td>
                    <td></td><td></td><td></td><td></td>
                </tr>
                <tr>
                    <td style="text-align:center;padding:4px 6px;">硬度</td>
                    <td style="text-align:center;padding:4px 6px;">[N]</td>
                    <td style="text-align:center;padding:4px 6px;">%11</td>
                    <td style="text-align:center;padding:4px 6px;">%12</td>
                    <td style="text-align:center;padding:4px 6px;">%13</td>
                    <td style="text-align:center;padding:4px 6px;">%14</td>
                    <td style="text-align:center;padding:4px 6px;">%15</td>
                    <td></td><td></td><td></td><td></td>
                </tr>
            </table>
        )").arg(formatDouble(result.thicknessNominal, 1))
           .arg(formatDouble(result.thicknessAvg, 2))
           .arg(formatDouble(result.thicknessMax, 2))
           .arg(formatDouble(result.thicknessMin, 2))
           .arg(result.thicknessCount > 0 ? QString::number(result.thicknessCount) : "")
           .arg(formatDouble(result.diameterNominal, 1))
           .arg(formatDouble(result.diameterAvg, 2))
           .arg(formatDouble(result.diameterMax, 2))
           .arg(formatDouble(result.diameterMin, 2))
           .arg(result.diameterCount > 0 ? QString::number(result.diameterCount) : "")
           .arg(formatDouble(result.hardnessNominal, 0))
           .arg(formatDouble(result.hardnessAvg, 1))
           .arg(formatDouble(result.hardnessMax, 1))
           .arg(formatDouble(result.hardnessMin, 1))
           .arg(result.hardnessCount > 0 ? QString::number(result.hardnessCount) : "");
    }
    
    // 汇总信息
    html += QString(R"(
        <div style="margin:20px 0;">
            <div style="margin:6px 0;font-size:12px;">自动测量起始时间　　　　　　%1</div>
            <div style="margin:6px 0;font-size:12px;">自动测量停止时间　　　　　　%2</div>
            <div style="margin:6px 0;font-size:12px;">测量药片总数　　　　　　　　%3 片</div>
            <div style="margin:6px 0;font-size:12px;">重量测量药片数量　　　　　　%4 片</div>
            <div style="margin:6px 0;font-size:12px;">重量不合格药片数量　　　　　%5 片</div>
            <div style="margin:6px 0;font-size:12px;">厚度测量药片数量　　　　　　%6 片</div>
            <div style="margin:6px 0;font-size:12px;">厚度不合格药片数量　　　　　%7 片</div>
            <div style="margin:6px 0;font-size:12px;">直径/长度测量药片数量　　　　%8 片</div>
            <div style="margin:6px 0;font-size:12px;">直径/长度不合格药片数量　　　%9 片</div>
            <div style="margin:6px 0;font-size:12px;">硬度测量药片数量　　　　　　%10 片</div>
            <div style="margin:6px 0;font-size:12px;">硬度不合格药片数量　　　　　%11 片</div>
        </div>
        <div style="margin-top:30px;text-align:center;font-size:11px;color:#333;">
            * 结果日志仅对自动测量时间段内的结果进行分析。
        </div>
    )").arg(m_resultSummary.autoStartTime)
       .arg(m_resultSummary.autoStopTime)
       .arg(m_resultSummary.totalTablets > 0 ? QString::number(m_resultSummary.totalTablets) : "xxx")
       .arg(m_resultSummary.weightMeasured > 0 ? QString::number(m_resultSummary.weightMeasured) : "")
       .arg(m_resultSummary.weightFailed > 0 ? QString::number(m_resultSummary.weightFailed) : "")
       .arg(m_resultSummary.thicknessMeasured > 0 ? QString::number(m_resultSummary.thicknessMeasured) : "")
       .arg(m_resultSummary.thicknessFailed > 0 ? QString::number(m_resultSummary.thicknessFailed) : "")
       .arg(m_resultSummary.diameterMeasured > 0 ? QString::number(m_resultSummary.diameterMeasured) : "")
       .arg(m_resultSummary.diameterFailed > 0 ? QString::number(m_resultSummary.diameterFailed) : "")
       .arg(m_resultSummary.hardnessMeasured > 0 ? QString::number(m_resultSummary.hardnessMeasured) : "")
       .arg(m_resultSummary.hardnessFailed > 0 ? QString::number(m_resultSummary.hardnessFailed) : "");
    
    return html;
}

QString D4ReportPrinter::generateChangeLogPage()
{
    QString html = generatePageHeader("更改记录");
    
    html += QString(R"(
        <div style="font-size:18px;font-weight:bold;margin:20px 0 15px 0;">更改记录</div>
        <div style="font-size:12px;margin-bottom:15px;">%1</div>
    )").arg(m_reportInfo.date);
    
    for (const auto& record : m_changeLogs) {
        html += QString(R"(
            <div style="margin:4px 0;font-size:11px;">
                <span style="display:inline-block;width:70px;">%1</span>
                <span style="display:inline-block;width:80px;">%2</span>
                %3
            </div>
        )").arg(record.time).arg(record.type).arg(record.detail);
    }
    
    return html;
}

QString D4ReportPrinter::generateHtml()
{
    QString html = R"(
<!DOCTYPE html>
<html>
<head>
    <meta charset="UTF-8">
    <style>
        * { margin: 0; padding: 0; box-sizing: border-box; }
        body {
            font-family: "Microsoft YaHei", "SimSun", sans-serif;
            font-size: 11px;
            line-height: 1.4;
            color: #000;
            background: #fff;
        }
    </style>
</head>
<body>
)";
    
    // 目录页
    html += "<div style='page-break-after:always;'>" + generateTocPage() + "</div>";
    
    // 配方页
    html += "<div style='page-break-after:always;'>" + generateRecipePage() + "</div>";
    
    // 生产日志页
    html += "<div style='page-break-after:always;'>" + generateProductionLogPage() + "</div>";
    
    // 结果日志页
    html += "<div style='page-break-after:always;'>" + generateResultLogPage() + "</div>";
    
    // 更改记录页
    html += "<div>" + generateChangeLogPage() + "</div>";
    
    html += "</body></html>";
    
    return html;
}

bool D4ReportPrinter::printToPdf(const QString& filePath)
{
    QString html = generateHtml();
    
    QTextDocument doc;
    doc.setHtml(html);
    doc.setPageSize(QSizeF(210 * 72 / 25.4, 297 * 72 / 25.4)); // A4 size in points
    
    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(filePath);
    printer.setPageSize(QPageSize(QPageSize::A4));
    printer.setPageMargins(QMarginsF(15, 15, 15, 15), QPageLayout::Millimeter);
    
    doc.print(&printer);
    
    qDebug() << "PDF report saved to:" << filePath;
    return true;
}
