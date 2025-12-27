#include "D4ReportPrinter.h"
#include <QWebEnginePage>
#include <QPageLayout>
#include <QPageSize>
#include <QMarginsF>
#include <QFile>
#include <QBuffer>
#include <QImage>
#include <QDebug>
#include <QCoreApplication>
#include <QEventLoop>

D4ReportPrinter::D4ReportPrinter(QObject* parent)
    : QObject(parent)
    , m_webPage(nullptr)
{
    m_logoPath = QCoreApplication::applicationDirPath() + "/resourses/images/DT-STAR_LOGO.png";
}

D4ReportPrinter::~D4ReportPrinter()
{
    if (m_webPage) {
        m_webPage->deleteLater();
    }
}

void D4ReportPrinter::setReportInfo(const ReportInfo& info) { m_reportInfo = info; }
void D4ReportPrinter::setRecipeData(const RecipeData& data) { m_recipeData = data; }
void D4ReportPrinter::setProductionLogs(const QList<ProductionLogRecord>& logs) { m_productionLogs = logs; }
void D4ReportPrinter::setResultLogs(const QList<ResultLogData>& logs) { m_resultLogs = logs; }
void D4ReportPrinter::setResultSummary(const ResultSummary& summary) { m_resultSummary = summary; }
void D4ReportPrinter::setChangeLogs(const QList<ChangeRecord>& logs) { m_changeLogs = logs; }

QString D4ReportPrinter::formatDouble(double value, int precision)
{
    if (value < 0) return QString();
    return QString::number(value, 'f', precision);
}

QString D4ReportPrinter::getLogoBase64()
{
    // 从Qt资源文件加载logo
    QImage image(":/images/DT-STAR_LOGO.png");
    if (image.isNull()) {
        qWarning() << "Failed to load logo from Qt resource: :/images/DT-STAR_LOGO.png";
        return QString();
    }
    QByteArray byteArray;
    QBuffer buffer(&byteArray);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, "PNG");
    return QString::fromLatin1(byteArray.toBase64());
}

QString D4ReportPrinter::getCssStyles()
{
    return R"(
        @page {
            size: A4;
            margin: 12mm 30mm 15mm 30mm;
        }
        
        * {
            margin: 0;
            padding: 0;
            box-sizing: border-box;
        }
        
        body {
            font-family: Arial, "FangSong", "FZFangSong-Z02", "STFangsong", "仿宋", serif;
            font-size: 11pt;
            line-height: 1.3;
            color: #000;
        }
        
        .page {
            page-break-after: always;
            position: relative;
            min-height: 100%;
        }
        
        .page:last-child {
            page-break-after: auto;
        }
        
        /* 页眉容器 */
        .header-container {
            display: flex;
            align-items: flex-start;
            margin-bottom: 12px;
            width: 100%;
        }
        
        /* 页眉表格 */
        .header-table {
            flex: 1;
            border-collapse: collapse;
            border: 1px solid #000;
            table-layout: fixed;
            font-family: "FangSong", "FZFangSong-Z02", "STFangsong", "仿宋", serif;
        }
        
        .header-table td {
            border: 1px solid #000;
            padding: 3px 6px;
            font-size: 9pt;
            vertical-align: middle;
        }
        
        .header-table .report-type {
            font-weight: bold;
        }
        
        .header-table .logo-cell {
            text-align: center;
        }
        
        /* 页眉Logo - DT-STAR */
        .header-logo {
            margin-left: 8px;
            margin-right: 5px;
            display: flex;
            align-items: center;
            justify-content: center;
            flex-shrink: 0;
            align-self: center;
        }
        
        .header-logo img {
            height: 28px;
            display: block;
        }
        
        /* 页面标题 - 方正黑体 4号 */
        .page-title {
            font-family: "SimHei", "FZHei-B01", "Microsoft YaHei", sans-serif;
            font-size: 14pt;
            font-weight: bold;
            margin: 15px 0 10px 0;
        }
        
        .page-date {
            font-size: 11px;
            margin-bottom: 10px;
        }
        
        /* 目录 - 方正仿宋 小四 */
        .toc-item {
            display: flex;
            align-items: baseline;
            margin: 12px 0;
            font-family: "FangSong", "FZFangSong-Z02", "STFangsong", "仿宋", serif;
            font-size: 12pt;
        }
        
        .toc-title { flex-shrink: 0; }
        .toc-dots { flex-grow: 1; border-bottom: 1px dotted #000; margin: 0 8px; }
        .toc-page { flex-shrink: 0; }
        
        /* 配方 */
        .recipe-item {
            margin: 4px 0;
            font-size: 11pt;
        }
        
        .recipe-note {
            margin-top: 15px;
            font-size: 11pt;
            color: #333;
        }
        
        /* 数据表格 - 生产日志 */
        .data-table {
            width: 100%;
            border-collapse: collapse;
            font-size: 11pt;
            margin-bottom: 10px;
        }
        
        .data-table th,
        .data-table td {
            border: none;
            padding: 2px 4px;
            text-align: center;
        }
        
        .data-table th {
            background-color: transparent;
            font-weight: normal;
        }
        
        .data-table .unit {
            font-size: 11pt;
            color: #333;
        }
        
        .out-of-spec-t1 {
            color: #B8860B;
            background-color: #FFFACD;
        }
        
        .out-of-spec-t2 {
            color: #ff0000;
            text-decoration: underline;
        }
        
        /* 结果表格 - 结果日志 */
        .result-table {
            width: 100%;
            border-collapse: collapse;
            font-size: 11pt;
            margin-bottom: 15px;
        }
        
        .result-table th,
        .result-table td {
            border: none;
            padding: 3px 4px;
            text-align: center;
        }
        
        /* 汇总 */
        .summary-section {
            margin: 15px 0;
        }
        
        .summary-item {
            margin: 4px 0;
            font-size: 11pt;
            display: flex;
        }
        
        .summary-label {
            width: 180px;
            flex-shrink: 0;
        }
        
        .summary-note {
            margin-top: 20px;
            text-align: center;
            font-size: 11pt;
            color: #333;
        }
        
        /* 更改记录 */
        .change-item {
            margin: 3px 0;
            font-size: 11pt;
        }
        
        /* 页脚 - 方正仿宋 小五，英文Arial */
        .page-footer {
            position: fixed;
            bottom: 0;
            left: 0;
            right: 0;
            text-align: center;
            font-family: Arial, "FangSong", "FZFangSong-Z02", "STFangsong", "仿宋", serif;
            font-size: 9pt;
            color: #666;
            padding: 5px 0;
        }
        
        /* 使用running header/footer */
        @page {
            @bottom-center {
                content: "第 " counter(page) " 页 / 共 " counter(pages) " 页";
                font-family: Arial, "FangSong", "FZFangSong-Z02", "STFangsong", "仿宋", serif;
                font-size: 9pt;
                color: #666;
            }
        }
    )";
}

QString D4ReportPrinter::generatePageHeader(const QString& reportType, int pageNum)
{
    QString logoHtml;
    QString logoBase64 = getLogoBase64();
    if (!logoBase64.isEmpty()) {
        logoHtml = QString("<img src='data:image/png;base64,%1' style='height:28px;'/>").arg(logoBase64);
    } else {
        logoHtml = "<span style='color:#008B8B;font-weight:bold;font-size:14px;'>DT-STAR</span>";
    }
    
    return QString(R"(
        <div class="header-container">
            <table class="header-table">
                <tr>
                    <td class="report-type" style="width:40%%;">%1</td>
                    <td style="width:30%%;">机器号：%2</td>
                    <td class="logo-cell" style="width:30%%;" rowspan="2">客户 LOGO</td>
                </tr>
                <tr>
                    <td>产品名称：%3</td>
                    <td>批号：%4</td>
                </tr>
                <tr>
                    <td>操作人员姓名：%5</td>
                    <td>日期：%6</td>
                    <td>%7</td>
                </tr>
            </table>
            <div class="header-logo">%8</div>
        </div>
    )").arg(reportType)
       .arg(m_reportInfo.machineNo)
       .arg(m_reportInfo.productName)
       .arg(m_reportInfo.batchNo)
       .arg(m_reportInfo.operatorName)
       .arg(m_reportInfo.date)
       .arg(m_reportInfo.pressNo.isEmpty() ? "D4" : m_reportInfo.pressNo)
       .arg(logoHtml);
}

QString D4ReportPrinter::generateTocPage()
{
    QString html = "<div class='page'>";
    html += generatePageHeader("目录", 1);
    
    html += R"(
        <div class="page-title">目录</div>
        <div class="toc-item"><span class="toc-title">配方</span><span class="toc-dots"></span><span class="toc-page">2</span></div>
        <div class="toc-item"><span class="toc-title">生产日志</span><span class="toc-dots"></span><span class="toc-page">3</span></div>
        <div class="toc-item"><span class="toc-title">结果日志</span><span class="toc-dots"></span><span class="toc-page">4</span></div>
        <div class="toc-item"><span class="toc-title">更改记录</span><span class="toc-dots"></span><span class="toc-page">5</span></div>
    </div>
    )";
    
    return html;
}

QString D4ReportPrinter::generateRecipePage()
{
    QString html = "<div class='page'>";
    html += generatePageHeader("配方", 2);
    
    html += "<div class='page-title'>配方</div>";
    
    auto addItem = [&](const QString& text) {
        html += QString("<div class='recipe-item'>%1</div>").arg(text);
    };
    
    addItem(QString("配方名称：%1").arg(m_recipeData.recipeName));
    addItem(QString("片型：%1").arg(m_recipeData.tabletType));
    addItem(QString("自动取样间隔：%1 分钟").arg(m_recipeData.samplingInterval));
    
    addItem(QString("标准片重：%1 mg").arg(formatDouble(m_recipeData.weightStd, 0)));
    addItem(QString("片重允许上偏差：%1 mg").arg(formatDouble(m_recipeData.weightUpperTol, 0)));
    addItem(QString("片重允许下偏差：%1 mg").arg(formatDouble(m_recipeData.weightLowerTol, 0)));
    addItem(QString("片重不合格上限：%1 mg").arg(formatDouble(m_recipeData.weightUpperLimit, 0)));
    addItem(QString("片重不合格下限：%1 mg").arg(formatDouble(m_recipeData.weightLowerLimit, 0)));
    
    addItem(QString("标准厚度：%1 mm").arg(formatDouble(m_recipeData.thicknessStd, 1)));
    addItem(QString("厚度允许上偏差：%1 mm").arg(formatDouble(m_recipeData.thicknessUpperTol, 1)));
    addItem(QString("厚度允许下偏差：%1 mm").arg(formatDouble(m_recipeData.thicknessLowerTol, 1)));
    addItem(QString("厚度不合格上限：%1 mm").arg(formatDouble(m_recipeData.thicknessUpperLimit, 1)));
    addItem(QString("厚度不合格下限：%1 mm").arg(formatDouble(m_recipeData.thicknessLowerLimit, 1)));
    
    addItem(QString("标准长度或直径：%1 mm").arg(formatDouble(m_recipeData.diameterStd, 0)));
    addItem(QString("长度或直径允许上偏差：%1 mm").arg(formatDouble(m_recipeData.diameterUpperTol, 1)));
    addItem(QString("长度或直径允许下偏差：%1 mm").arg(formatDouble(m_recipeData.diameterLowerTol, 1)));
    addItem(QString("长度或直径不合格上限：%1 mm").arg(formatDouble(m_recipeData.diameterUpperLimit, 1)));
    addItem(QString("长度或直径不合格下限：%1 mm").arg(formatDouble(m_recipeData.diameterLowerLimit, 1)));
    
    addItem(QString("标准硬度：%1 N").arg(formatDouble(m_recipeData.hardnessStd, 0)));
    addItem(QString("硬度允许上偏差：%1 N").arg(formatDouble(m_recipeData.hardnessUpperTol, 0)));
    addItem(QString("硬度允许下偏差：%1 N").arg(formatDouble(m_recipeData.hardnessLowerTol, 0)));
    addItem(QString("硬度不合格上限：%1 N").arg(formatDouble(m_recipeData.hardnessUpperLimit, 0)));
    addItem(QString("硬度不合格下限：%1 N").arg(formatDouble(m_recipeData.hardnessLowerLimit, 0)));
    
    addItem(QString("是否留样？：%1").arg(m_recipeData.enableSampling ? "是" : "否"));
    if (m_recipeData.enableSampling) {
        addItem(QString("留样杯号：%1").arg(m_recipeData.samplingCupNo));
    }
    
    html += "<div class='recipe-note'>*注：如需留样，留样盒序号亦会被记录。</div>";
    html += "</div>";
    
    return html;
}

QString D4ReportPrinter::generateProductionLogPages()
{
    QString html;
    
    // 检查是否有数据
    if (m_productionLogs.isEmpty()) {
        // 没有数据时显示"暂无数据"
        html += "<div class='page'>";
        html += generatePageHeader("生产日志", 3);
        html += "<div class='page-title'>生产日志</div>";
        html += R"(
            <div style="text-align: center; margin-top: 100px; font-size: 14pt; color: #666;">
                暂无数据
            </div>
            <div style="text-align: center; margin-top: 20px; font-size: 11pt; color: #999;">
                自上次系统开机以来尚无检测记录
            </div>
        )";
        html += "</div>";
        return html;
    }
    
    int rowsPerPage = 45;
    int totalRows = m_productionLogs.size();
    int pageCount = (totalRows + rowsPerPage - 1) / rowsPerPage;
    if (pageCount == 0) pageCount = 1;
    
    for (int page = 0; page < pageCount; page++) {
        html += "<div class='page'>";
        html += generatePageHeader("生产日志", 3 + page);
        
        if (page == 0) {
            html += "<div class='page-title'>生产日志</div>";
        }
        
        html += R"(
            <table class="data-table">
                <tr>
                    <th style="width:12%;">时间</th>
                    <th style="width:12%;">模式</th>
                    <th style="width:16%;">重量<br/><span class="unit">[mg]</span></th>
                    <th style="width:16%;">厚度<br/><span class="unit">[mm]</span></th>
                    <th style="width:20%;">长度/直径<br/><span class="unit">[mm]</span></th>
                    <th style="width:14%;">硬度<br/><span class="unit">[N]</span></th>
                </tr>
        )";
        
        int startRow = page * rowsPerPage;
        int endRow = qMin(startRow + rowsPerPage, totalRows);
        
        for (int i = startRow; i < endRow; i++) {
            const auto& record = m_productionLogs[i];
            
            // 检查是否是日期分组标题行
            if (record.isDateHeader) {
                html += QString(R"(
                    <tr style="background-color: #e0e0e0;">
                        <td colspan="6" style="text-align: left; font-weight: bold; padding: 5px 10px;">
                            📅 %1
                        </td>
                    </tr>
                )").arg(record.date);
                continue;
            }
            
            // 判断各项数据是否超限
            // T1超限（允许偏差）- 黄色背景：值 > 标准值+上偏差 或 值 < 标准值-下偏差
            // T2超限（不合格限）- 红色带下划线：值 > 不合格上限 或 值 < 不合格下限（绝对值）
            auto getSpecClass = [](double value, double std, double t1UpperDev, double t1LowerDev, 
                                   double t2UpperLimit, double t2LowerLimit) -> QString {
                if (value < 0) return "";
                
                // T2超限判断：直接与不合格上下限比较（绝对值）
                if (value > t2UpperLimit || value < t2LowerLimit) {
                    return "class='out-of-spec-t2'";
                }
                
                // T1超限判断：与标准值±偏差比较
                double t1Upper = std + t1UpperDev;
                double t1Lower = std - t1LowerDev;
                if (value > t1Upper || value < t1Lower) {
                    return "class='out-of-spec-t1'";
                }
                
                return "";
            };
            
            QString weightClass = getSpecClass(record.weight, 
                m_recipeData.weightStd, 
                m_recipeData.weightUpperTol, m_recipeData.weightLowerTol,
                m_recipeData.weightUpperLimit, m_recipeData.weightLowerLimit);
            QString thicknessClass = getSpecClass(record.thickness,
                m_recipeData.thicknessStd, 
                m_recipeData.thicknessUpperTol, m_recipeData.thicknessLowerTol,
                m_recipeData.thicknessUpperLimit, m_recipeData.thicknessLowerLimit);
            QString diameterClass = getSpecClass(record.diameter,
                m_recipeData.diameterStd, 
                m_recipeData.diameterUpperTol, m_recipeData.diameterLowerTol,
                m_recipeData.diameterUpperLimit, m_recipeData.diameterLowerLimit);
            QString hardnessClass = getSpecClass(record.hardness,
                m_recipeData.hardnessStd, 
                m_recipeData.hardnessUpperTol, m_recipeData.hardnessLowerTol,
                m_recipeData.hardnessUpperLimit, m_recipeData.hardnessLowerLimit);
            
            QString modeText = record.isStatRow ? record.statType : record.mode;
            
            html += QString(R"(
                <tr>
                    <td>%1</td>
                    <td>%2</td>
                    <td %3>%4</td>
                    <td %5>%6</td>
                    <td %7>%8</td>
                    <td %9>%10</td>
                </tr>
            )").arg(record.time)
               .arg(modeText)
               .arg(weightClass)
               .arg(formatDouble(record.weight, 0))
               .arg(thicknessClass)
               .arg(formatDouble(record.thickness, 1))
               .arg(diameterClass)
               .arg(formatDouble(record.diameter, 1))
               .arg(hardnessClass)
               .arg(formatDouble(record.hardness, 0));
        }
        
        // 添加超限说明
        html += R"(
            </table>
            <div style="margin-top: 10px; font-size: 10pt; color: #333;">
                <span style="color: #B8860B; background-color: #FFFACD; padding: 2px 6px;">黄色</span> 表示超过T1允许偏差线&nbsp;&nbsp;&nbsp;
                <span style="color: #ff0000; text-decoration: underline; padding: 2px 6px;">红色下划线</span> 表示超过T2不合格限
            </div>
        )";
        
        html += "</div>";
    }
    
    return html;
}

QString D4ReportPrinter::generateResultLogPage()
{
    QString html = "<div class='page'>";
    html += generatePageHeader("结果日志", 4);
    
    html += "<div class='page-title'>结果日志</div>";
    
    for (const auto& result : m_resultLogs) {
        html += QString(R"(
            <table class="result-table">
                <tr>
                    <th style="width:11%%;">起始时间<br/>%1</th>
                    <th style="width:8%%;">单位</th>
                    <th style="width:9%%;">额定值</th>
                    <th style="width:9%%;">平均值</th>
                    <th style="width:9%%;">最大值</th>
                    <th style="width:9%%;">最小值</th>
                    <th style="width:9%%;">检测数量</th>
                    <th style="width:9%%;">&gt;T2+</th>
                    <th style="width:9%%;">&gt;T1+</th>
                    <th style="width:9%%;">&lt;T1-</th>
                    <th style="width:9%%;">&lt;T2-</th>
                </tr>
                <tr><td>重量</td><td>[mg]</td><td></td><td></td><td></td><td></td><td></td><td></td><td></td><td></td><td></td></tr>
                <tr><td>厚度</td><td>[mm]</td><td></td><td></td><td></td><td></td><td></td><td></td><td></td><td></td><td></td></tr>
                <tr><td>直径/长度</td><td>[mm]</td><td></td><td></td><td></td><td></td><td></td><td></td><td></td><td></td><td></td></tr>
                <tr><td>硬度</td><td>[N]</td><td></td><td></td><td></td><td></td><td></td><td></td><td></td><td></td><td></td></tr>
            </table>
        )").arg(result.startTime);
    }
    
    html += "<div class='summary-section'>";
    
    auto addSummary = [&](const QString& label, const QString& value) {
        html += QString("<div class='summary-item'><span class='summary-label'>%1</span><span>%2</span></div>")
            .arg(label).arg(value);
    };
    
    addSummary("自动测量起始时间", m_resultSummary.autoStartTime);
    addSummary("自动测量停止时间", m_resultSummary.autoStopTime);
    addSummary("测量药片总数", m_resultSummary.totalTablets > 0 ? QString("%1 片").arg(m_resultSummary.totalTablets) : "xxx 片");
    addSummary("重量测量药片数量", QString("%1 片").arg(m_resultSummary.weightMeasured > 0 ? QString::number(m_resultSummary.weightMeasured) : ""));
    addSummary("重量不合格药片数量", QString("%1 片").arg(m_resultSummary.weightFailed > 0 ? QString::number(m_resultSummary.weightFailed) : ""));
    addSummary("厚度测量药片数量", QString("%1 片").arg(m_resultSummary.thicknessMeasured > 0 ? QString::number(m_resultSummary.thicknessMeasured) : ""));
    addSummary("厚度不合格药片数量", QString("%1 片").arg(m_resultSummary.thicknessFailed > 0 ? QString::number(m_resultSummary.thicknessFailed) : ""));
    addSummary("直径/长度测量药片数量", QString("%1 片").arg(m_resultSummary.diameterMeasured > 0 ? QString::number(m_resultSummary.diameterMeasured) : ""));
    addSummary("直径/长度不合格药片数量", QString("%1 片").arg(m_resultSummary.diameterFailed > 0 ? QString::number(m_resultSummary.diameterFailed) : ""));
    addSummary("硬度测量药片数量", QString("%1 片").arg(m_resultSummary.hardnessMeasured > 0 ? QString::number(m_resultSummary.hardnessMeasured) : ""));
    addSummary("硬度不合格药片数量", QString("%1 片").arg(m_resultSummary.hardnessFailed > 0 ? QString::number(m_resultSummary.hardnessFailed) : ""));
    
    html += "</div>";
    html += "<div class='summary-note'>* 结果日志仅对自动测量时间段内的结果进行分析。</div>";
    html += "</div>";
    
    return html;
}

QString D4ReportPrinter::generateChangeLogPages()
{
    QString html;
    int rowsPerPage = 50;
    int totalRows = m_changeLogs.size();
    int pageCount = (totalRows + rowsPerPage - 1) / rowsPerPage;
    if (pageCount == 0) pageCount = 1;
    
    for (int page = 0; page < pageCount; page++) {
        html += "<div class='page'>";
        html += generatePageHeader("更改记录", 5 + page);
        
        if (page == 0) {
            html += "<div class='page-title'>更改记录</div>";
            html += QString("<div class='page-date'>%1</div>").arg(m_reportInfo.date);
        }
        
        int startRow = page * rowsPerPage;
        int endRow = qMin(startRow + rowsPerPage, totalRows);
        
        for (int i = startRow; i < endRow; i++) {
            const auto& record = m_changeLogs[i];
            html += QString("<div class='change-item'>%1  %2  %3</div>")
                .arg(record.time)
                .arg(record.type)
                .arg(record.detail);
        }
        
        html += "</div>";
    }
    
    return html;
}

QString D4ReportPrinter::generateHtml()
{
    QString html = "<!DOCTYPE html><html><head><meta charset='UTF-8'><style>";
    html += getCssStyles();
    html += "</style></head><body>";
    
    html += generateTocPage();
    html += generateRecipePage();
    html += generateProductionLogPages();
    html += generateResultLogPage();
    html += generateChangeLogPages();
    
    html += "</body></html>";
    
    return html;
}

void D4ReportPrinter::printToPdf(const QString& filePath)
{
    m_outputPath = filePath;
    
    if (m_webPage) {
        m_webPage->deleteLater();
    }
    
    m_webPage = new QWebEnginePage(this);
    
    QString html = generateHtml();
    
    // 连接加载完成信号
    connect(m_webPage, &QWebEnginePage::loadFinished, this, [this](bool ok) {
        if (!ok) {
            qWarning() << "Failed to load HTML content";
            emit pdfGenerated(false, m_outputPath);
            return;
        }
        
        // 设置页面布局 - 左右边距对称30mm
        QPageLayout layout(QPageSize(QPageSize::A4), 
                          QPageLayout::Portrait,
                          QMarginsF(30, 12, 30, 15),  // 左 上 右 下
                          QPageLayout::Millimeter);
        
        // 打印为PDF
        m_webPage->printToPdf(m_outputPath, layout);
        
        qDebug() << "PDF generation started:" << m_outputPath;
    });
    
    // 连接PDF生成完成信号
    connect(m_webPage, &QWebEnginePage::pdfPrintingFinished, this, [this](const QString& filePath, bool success) {
        qDebug() << "PDF generation finished:" << filePath << "Success:" << success;
        emit pdfGenerated(success, filePath);
    });
    
    // 加载HTML
    m_webPage->setHtml(html);
}
