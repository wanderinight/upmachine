#include "D4ReportDemo.h"
#include <QDebug>

bool D4ReportDemo::generateDemoReport(const QString& outputPath)
{
    D4ReportPrinter printer;
    
    printer.setReportInfo(createDemoReportInfo());
    printer.setRecipeData(createDemoRecipeData());
    printer.setProductionLogs(createDemoProductionLogs());
    printer.setResultLogs(createDemoResultLogs());
    printer.setResultSummary(createDemoResultSummary());
    printer.setChangeLogs(createDemoChangeLogs());
    
    return printer.printToPdf(outputPath);
}

D4ReportPrinter::ReportInfo D4ReportDemo::createDemoReportInfo()
{
    D4ReportPrinter::ReportInfo info;
    info.machineNo = "D4001";
    info.productName = "200mg 阿司匹林肠溶片";
    info.batchNo = "2025111601";
    info.operatorName = "张三";
    info.date = "2025.11.16";
    info.pressNo = "P3030";
    return info;
}

D4ReportPrinter::RecipeData D4ReportDemo::createDemoRecipeData()
{
    D4ReportPrinter::RecipeData data;
    data.recipeName = "200mg 阿司匹林肠溶片";
    data.tabletType = "1 圆片";
    data.samplingInterval = 30;
    
    data.weightStd = 200;
    data.weightUpperTol = 205;
    data.weightLowerTol = 195;
    data.weightUpperLimit = 210;
    data.weightLowerLimit = 190;
    data.weightSampleCount = 10;
    
    data.thicknessStd = 2.0;
    data.thicknessUpperTol = 2.1;
    data.thicknessLowerTol = 1.9;
    data.thicknessUpperLimit = 2.2;
    data.thicknessLowerLimit = 1.8;
    data.thicknessSampleCount = 10;
    
    data.diameterStd = 8;
    data.diameterUpperTol = 8.1;
    data.diameterLowerTol = 7.9;
    data.diameterUpperLimit = 8.2;
    data.diameterLowerLimit = 7.8;
    data.diameterSampleCount = 10;
    
    data.hardnessStd = 350;
    data.hardnessUpperTol = 375;
    data.hardnessLowerTol = 315;
    data.hardnessUpperLimit = 390;
    data.hardnessLowerLimit = 290;
    data.hardnessSampleCount = 5;
    
    data.enableSampling = false;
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
    logs.append({"14:39:10", "自动", 202, 2.0, 8.0, 355, false, ""});
    logs.append({"14:39:00", "自动", 202, 2.0, 8.0, 355, false, ""});
    logs.append({"14:38:50", "自动", 202, 2.0, 8.0, 355, false, ""});
    logs.append({"14:38:40", "自动", 202, 2.0, 8.0, 355, false, ""});
    logs.append({"14:38:30", "自动", 202, 2.0, 8.0, 355, false, ""});
    logs.append({"14:38:20", "自动", 202, 2.0, 8.0, 355, false, ""});
    logs.append({"14:38:10", "自动", 202, 2.0, 8.0, 355, false, ""});
    logs.append({"14:38:00", "自动", 202, 2.0, 8.0, 355, false, ""});
    logs.append({"14:37:50", "自动", 202, 2.0, 8.0, 355, false, ""});
    logs.append({"14:37:40", "自动", 202, 2.0, 8.0, 355, false, ""});
    
    // 第二组统计行
    logs.append({"14:09:10", "", -1, -1, -1, -1, true, "最小值"});
    logs.append({"14:09:10", "", -1, -1, -1, -1, true, "最大值"});
    logs.append({"14:09:10", "", -1, -1, -1, -1, true, "平均值"});
    
    // 第二组自动测量数据
    logs.append({"14:09:10", "自动", 202, 2.0, 8.0, -1, false, ""});
    logs.append({"14:09:00", "自动", 202, 2.0, 8.0, 355, false, ""});
    logs.append({"14:08:50", "自动", 202, 2.0, 8.0, 355, false, ""});
    logs.append({"14:08:40", "自动", 202, 2.0, 8.0, 355, false, ""});
    logs.append({"14:08:30", "自动", 202, 2.0, 8.0, 355, false, ""});
    logs.append({"14:08:20", "自动", 202, 2.0, 8.0, 355, false, ""});
    logs.append({"14:08:10", "自动", 202, 2.0, 8.0, -1, false, ""});
    logs.append({"14:08:00", "自动", 202, 2.0, 8.0, 355, false, ""});
    logs.append({"14:07:50", "自动", 202, 2.0, 8.0, 355, false, ""});
    logs.append({"14:07:40", "自动", 202, 2.0, 8.0, 355, false, ""});
    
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
    
    D4ReportPrinter::ResultLogData result1;
    result1.startTime = "14:37:40";
    result1.weightNominal = -1; result1.weightAvg = -1; result1.weightMax = -1; result1.weightMin = -1;
    result1.weightCount = 0; result1.weightT2Plus = 0; result1.weightT1Plus = 0; result1.weightT1Minus = 0; result1.weightT2Minus = 0;
    result1.thicknessNominal = -1; result1.thicknessAvg = -1; result1.thicknessMax = -1; result1.thicknessMin = -1;
    result1.thicknessCount = 0; result1.thicknessT2Plus = 0; result1.thicknessT1Plus = 0; result1.thicknessT1Minus = 0; result1.thicknessT2Minus = 0;
    result1.diameterNominal = -1; result1.diameterAvg = -1; result1.diameterMax = -1; result1.diameterMin = -1;
    result1.diameterCount = 0; result1.diameterT2Plus = 0; result1.diameterT1Plus = 0; result1.diameterT1Minus = 0; result1.diameterT2Minus = 0;
    result1.hardnessNominal = -1; result1.hardnessAvg = -1; result1.hardnessMax = -1; result1.hardnessMin = -1;
    result1.hardnessCount = 0; result1.hardnessT2Plus = 0; result1.hardnessT1Plus = 0; result1.hardnessT1Minus = 0; result1.hardnessT2Minus = 0;
    logs.append(result1);
    
    D4ReportPrinter::ResultLogData result2;
    result2.startTime = "14:07:40";
    result2.weightNominal = -1; result2.weightAvg = -1; result2.weightMax = -1; result2.weightMin = -1;
    result2.weightCount = 0; result2.weightT2Plus = 0; result2.weightT1Plus = 0; result2.weightT1Minus = 0; result2.weightT2Minus = 0;
    result2.thicknessNominal = -1; result2.thicknessAvg = -1; result2.thicknessMax = -1; result2.thicknessMin = -1;
    result2.thicknessCount = 0; result2.thicknessT2Plus = 0; result2.thicknessT1Plus = 0; result2.thicknessT1Minus = 0; result2.thicknessT2Minus = 0;
    result2.diameterNominal = -1; result2.diameterAvg = -1; result2.diameterMax = -1; result2.diameterMin = -1;
    result2.diameterCount = 0; result2.diameterT2Plus = 0; result2.diameterT1Plus = 0; result2.diameterT1Minus = 0; result2.diameterT2Minus = 0;
    result2.hardnessNominal = -1; result2.hardnessAvg = -1; result2.hardnessMax = -1; result2.hardnessMin = -1;
    result2.hardnessCount = 0; result2.hardnessT2Plus = 0; result2.hardnessT1Plus = 0; result2.hardnessT1Minus = 0; result2.hardnessT2Minus = 0;
    logs.append(result2);
    
    return logs;
}

D4ReportPrinter::ResultSummary D4ReportDemo::createDemoResultSummary()
{
    D4ReportPrinter::ResultSummary summary;
    summary.autoStartTime = "2025.11.16 14:07:40";
    summary.autoStopTime = "2025.11.16 14:39:10";
    summary.totalTablets = 0;  // xxx
    summary.weightMeasured = 0;
    summary.weightFailed = 0;
    summary.thicknessMeasured = 0;
    summary.thicknessFailed = 0;
    summary.diameterMeasured = 0;
    summary.diameterFailed = 0;
    summary.hardnessMeasured = 0;
    summary.hardnessFailed = 0;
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
