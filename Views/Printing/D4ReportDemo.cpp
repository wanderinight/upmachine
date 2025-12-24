#include "D4ReportDemo.h"

D4ReportDemo::D4ReportDemo(QObject* parent)
    : QObject(parent)
    , m_printer(nullptr)
{
}

D4ReportDemo::~D4ReportDemo()
{
    if (m_printer) {
        m_printer->deleteLater();
    }
}

void D4ReportDemo::generateDemoReport(const QString& outputPath)
{
    if (m_printer) {
        m_printer->deleteLater();
    }
    
    m_printer = new D4ReportPrinter(this);
    
    m_printer->setReportInfo(createDemoReportInfo());
    m_printer->setRecipeData(createDemoRecipeData());
    m_printer->setProductionLogs(createDemoProductionLogs());
    m_printer->setResultLogs(createDemoResultLogs());
    m_printer->setResultSummary(createDemoResultSummary());
    m_printer->setChangeLogs(createDemoChangeLogs());
    
    connect(m_printer, &D4ReportPrinter::pdfGenerated, this, &D4ReportDemo::reportGenerated);
    
    m_printer->printToPdf(outputPath);
}

void D4ReportDemo::generateDemoReportFromRecipe(const QString& outputPath, const QJsonObject& recipeData)
{
    if (m_printer) {
        m_printer->deleteLater();
    }
    
    m_printer = new D4ReportPrinter(this);
    
    m_printer->setReportInfo(createDemoReportInfo(recipeData));
    m_printer->setRecipeData(createDemoRecipeData(recipeData));
    m_printer->setProductionLogs(createDemoProductionLogs());
    m_printer->setResultLogs(createDemoResultLogs());
    m_printer->setResultSummary(createDemoResultSummary());
    m_printer->setChangeLogs(createDemoChangeLogs());
    
    connect(m_printer, &D4ReportPrinter::pdfGenerated, this, &D4ReportDemo::reportGenerated);
    
    m_printer->printToPdf(outputPath);
}

D4ReportPrinter::ReportInfo D4ReportDemo::createDemoReportInfo(const QJsonObject& recipeData)
{
    D4ReportPrinter::ReportInfo info;
    info.machineNo = "D4001";
    
    // 从配方数据中获取产品名称，如果没有则使用默认值
    if (!recipeData.isEmpty() && recipeData.contains("productName")) {
        info.productName = recipeData["productName"].toString();
        if (info.productName.isEmpty()) {
            info.productName = "200mg 阿司匹林肠溶片";
        }
    } else {
        info.productName = "200mg 阿司匹林肠溶片";
    }
    
    info.batchNo = "2025111601";
    info.operatorName = "张三";
    info.date = "2025.11.16";
    info.pressNo = "P3030";
    return info;
}

D4ReportPrinter::RecipeData D4ReportDemo::createDemoRecipeData(const QJsonObject& recipeData)
{
    D4ReportPrinter::RecipeData data;
    
    // 如果传入了配方数据，从中提取信息
    if (!recipeData.isEmpty()) {
        // 配方名称
        if (recipeData.contains("recipeName")) {
            data.recipeName = recipeData["recipeName"].toString();
        }
        if (data.recipeName.isEmpty()) {
            data.recipeName = "200mg 阿司匹林肠溶片";
        }
        
        // 基础设定
        if (recipeData.contains("basic") && recipeData["basic"].isObject()) {
            QJsonObject basic = recipeData["basic"].toObject();
            
            // 片型
            if (basic.contains("shape")) {
                QString shape = basic["shape"].toString();
                int shapeIndex = basic.value("shapeIndex").toInt(0);
                data.tabletType = QString("%1 %2").arg(shapeIndex + 1).arg(shape);
            }
            
            // 检测间隔
            if (basic.contains("interval")) {
                data.samplingInterval = basic["interval"].toInt(30);
            }
            
            // 留样信息
            if (basic.contains("enableSample")) {
                data.enableSampling = basic["enableSample"].toBool(false);
            }
            if (basic.contains("sampleCupNo")) {
                data.samplingCupNo = basic["sampleCupNo"].toInt(0);
            }
        }
        
        // 质量容差指标
        if (recipeData.contains("tolerance") && recipeData["tolerance"].isObject()) {
            QJsonObject tolerance = recipeData["tolerance"].toObject();
            
            // 片重
            if (tolerance.contains("weight") && tolerance["weight"].isObject()) {
                QJsonObject weight = tolerance["weight"].toObject();
                data.weightStd = weight["std"].toDouble(200);
                data.weightUpperTol = weight["upDev"].toDouble(5);
                data.weightLowerTol = weight["lowDev"].toDouble(5);
                data.weightUpperLimit = weight["upLim"].toDouble(10);
                data.weightLowerLimit = weight["lowLim"].toDouble(10);
            }
            
            // 厚度
            if (tolerance.contains("thickness") && tolerance["thickness"].isObject()) {
                QJsonObject thickness = tolerance["thickness"].toObject();
                data.thicknessStd = thickness["std"].toDouble(2.0);
                data.thicknessUpperTol = thickness["upDev"].toDouble(0.1);
                data.thicknessLowerTol = thickness["lowDev"].toDouble(0.1);
                data.thicknessUpperLimit = thickness["upLim"].toDouble(0.2);
                data.thicknessLowerLimit = thickness["lowLim"].toDouble(0.2);
            }
            
            // 长度/直径
            if (tolerance.contains("length") && tolerance["length"].isObject()) {
                QJsonObject length = tolerance["length"].toObject();
                data.diameterStd = length["std"].toDouble(8);
                data.diameterUpperTol = length["upDev"].toDouble(0.1);
                data.diameterLowerTol = length["lowDev"].toDouble(0.1);
                data.diameterUpperLimit = length["upLim"].toDouble(0.2);
                data.diameterLowerLimit = length["lowLim"].toDouble(0.2);
            }
            
            // 硬度
            if (tolerance.contains("hardness") && tolerance["hardness"].isObject()) {
                QJsonObject hardness = tolerance["hardness"].toObject();
                data.hardnessStd = hardness["std"].toDouble(350);
                data.hardnessUpperTol = hardness["upDev"].toDouble(25);
                data.hardnessLowerTol = hardness["lowDev"].toDouble(35);
                data.hardnessUpperLimit = hardness["upLim"].toDouble(40);
                data.hardnessLowerLimit = hardness["lowLim"].toDouble(60);
            }
        }
    } else {
        // 使用默认模拟数据
        data.recipeName = "200mg 阿司匹林肠溶片";
        data.tabletType = "1 圆片";
        data.samplingInterval = 30;
        
        data.weightStd = 200;
        data.weightUpperTol = 205;
        data.weightLowerTol = 195;
        data.weightUpperLimit = 210;
        data.weightLowerLimit = 190;
        
        data.thicknessStd = 2.0;
        data.thicknessUpperTol = 2.1;
        data.thicknessLowerTol = 1.9;
        data.thicknessUpperLimit = 2.2;
        data.thicknessLowerLimit = 1.8;
        
        data.diameterStd = 8;
        data.diameterUpperTol = 8.1;
        data.diameterLowerTol = 7.9;
        data.diameterUpperLimit = 8.2;
        data.diameterLowerLimit = 7.8;
        
        data.hardnessStd = 350;
        data.hardnessUpperTol = 375;
        data.hardnessLowerTol = 315;
        data.hardnessUpperLimit = 390;
        data.hardnessLowerLimit = 290;
        
        data.enableSampling = false;
    }
    
    // 这些字段忽略，使用固定值
    data.weightSampleCount = 10;
    data.thicknessSampleCount = 10;
    data.diameterSampleCount = 10;
    data.hardnessSampleCount = 5;
    data.samplingCount = 0;
    
    return data;
}

QList<D4ReportPrinter::ProductionLogRecord> D4ReportDemo::createDemoProductionLogs()
{
    QList<D4ReportPrinter::ProductionLogRecord> logs;
    
    // 手动测量数据
    logs.append({"14:58:11", "手动", -1, -1, -1, 320, false, ""});
    logs.append({"14:56:44", "手动", -1, -1, -1, 349, false, ""});
    logs.append({"14:54:21", "手动", -1, -1, -1, 317, false, ""});
    logs.append({"14:50:44", "手动", 202, -1, -1, -1, false, ""});
    logs.append({"14:50:22", "手动", 202, -1, -1, -1, false, ""});
    logs.append({"14:49:47", "手动", 202, -1, -1, -1, false, ""});
    logs.append({"14:48:59", "手动", 202, -1, -1, -1, false, ""});
    logs.append({"14:48:21", "手动", 202, -1, -1, -1, false, ""});
    
    // 统计行
    logs.append({"14:39:10", "", -1, -1, -1, -1, true, "最小值"});
    logs.append({"14:39:10", "", -1, -1, -1, -1, true, "最大值"});
    logs.append({"14:39:10", "", -1, -1, -1, -1, true, "平均值"});
    
    // 自动测量数据
    for (int i = 0; i < 10; i++) {
        QString time = QString("14:%1:%2").arg(39 - i / 6, 2, 10, QChar('0')).arg((10 - i % 6) * 10, 2, 10, QChar('0'));
        logs.append({time, "自动", 202, 2.0, 8.0, 355, false, ""});
    }
    
    // 第二组统计行
    logs.append({"14:09:10", "", -1, -1, -1, -1, true, "最小值"});
    logs.append({"14:09:10", "", -1, -1, -1, -1, true, "最大值"});
    logs.append({"14:09:10", "", -1, -1, -1, -1, true, "平均值"});
    
    // 第二组自动测量数据
    for (int i = 0; i < 10; i++) {
        QString time = QString("14:%1:%2").arg(9 - i / 6, 2, 10, QChar('0')).arg((10 - i % 6) * 10, 2, 10, QChar('0'));
        logs.append({time, "自动", 202, 2.0, 8.0, 355, false, ""});
    }
    
    // 更多手动数据（包含超标数据）
    logs.append({"13:55:17", "手动", -1, -1, -1, 320, false, ""});
    logs.append({"13:55:04", "手动", -1, -1, -1, 349, false, ""});
    logs.append({"13:49:58", "手动", -1, -1, -1, 317, false, ""});
    logs.append({"13:48:07", "手动", 199, -1, -1, -1, false, ""});
    logs.append({"13:46:33", "手动", 212, -1, -1, -1, false, ""});  // 超标
    logs.append({"13:45:57", "手动", 199, -1, -1, -1, false, ""});
    logs.append({"13:45:13", "手动", 206, -1, -1, -1, false, ""});  // 超标
    logs.append({"13:45:00", "手动", 202, -1, -1, -1, false, ""});
    
    return logs;
}

QList<D4ReportPrinter::ResultLogData> D4ReportDemo::createDemoResultLogs()
{
    QList<D4ReportPrinter::ResultLogData> logs;
    
    D4ReportPrinter::ResultLogData result1 = {};
    result1.startTime = "14:37:40";
    logs.append(result1);
    
    D4ReportPrinter::ResultLogData result2 = {};
    result2.startTime = "14:07:40";
    logs.append(result2);
    
    return logs;
}

D4ReportPrinter::ResultSummary D4ReportDemo::createDemoResultSummary()
{
    D4ReportPrinter::ResultSummary summary = {};
    summary.autoStartTime = "2025.11.16 14:07:40";
    summary.autoStopTime = "2025.11.16 14:39:10";
    summary.totalTablets = 0;
    return summary;
}

QList<D4ReportPrinter::ChangeRecord> D4ReportDemo::createDemoChangeLogs()
{
    QList<D4ReportPrinter::ChangeRecord> logs;
    
    logs.append({"15:58:01", "操作员登出：", "张三 操作员权限等级 3"});
    logs.append({"15:46:20", "其他：", "启动自校准"});
    logs.append({"15:45:50", "控制：", "批次结束 自动生成报告"});
    logs.append({"14:58:11", "控制：", "手动测量 硬度"});
    logs.append({"14:56:44", "控制：", "手动测量 硬度"});
    logs.append({"14:54:21", "控制：", "手动测量 硬度"});
    logs.append({"14:50:44", "控制：", "手动测量 重量"});
    logs.append({"14:50:22", "控制：", "手动测量 重量"});
    logs.append({"14:49:47", "控制：", "手动测量 重量"});
    logs.append({"14:48:59", "控制：", "手动测量 重量"});
    logs.append({"14:48:21", "控制：", "手动测量 重量"});
    logs.append({"14:45:58", "控制：", "更改模式→手动模式"});
    logs.append({"14:45:41", "控制：", "自动测量结束"});
    logs.append({"14:07:29", "控制：", "自动测量开始 / 不留样"});
    logs.append({"13:59:16", "控制：", "更改模式→自动测量"});
    logs.append({"13:55:17", "控制：", "手动测量 硬度"});
    logs.append({"13:55:04", "控制：", "手动测量 硬度"});
    logs.append({"13:49:58", "控制：", "手动测量 硬度"});
    logs.append({"13:48:07", "控制：", "手动测量 重量"});
    logs.append({"13:46:33", "控制：", "手动测量 重量"});
    logs.append({"13:45:57", "控制：", "手动测量 重量"});
    logs.append({"13:45:13", "控制：", "手动测量 重量"});
    logs.append({"13:45:00", "控制：", "手动测量 重量"});
    logs.append({"13:44:54", "控制：", "更改模式→手动模式"});
    logs.append({"13:44:52", "控制：", "调用配方→200mg 阿司匹林肠溶片"});
    logs.append({"13:43:45", "其他：", "启动自校准"});
    logs.append({"13:43:44", "操作员登录：", "张三 操作员权限等级 3"});
    logs.append({"13:42:38", "控制：", "机器 开"});
    
    return logs;
}
