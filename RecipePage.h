#pragma once

#include <QWidget>
#include <QScrollArea>
#include <QGroupBox>
#include <QComboBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QPushButton>
#include <QGridLayout>
#include <QFormLayout>

class RecipePage : public QWidget
{
    Q_OBJECT

public:
    explicit RecipePage(QWidget* parent = nullptr);
    ~RecipePage();

    // 获取当前界面配置的数据（示例接口）
    // void getRecipeData(RecipeData& data); 

private slots:
    void onSaveClicked();
    void onCancelClicked();

    // 逻辑联动：当勾选框变化时，禁用/启用对应的输入框
    void onSampleCheckToggled(bool checked);
    void onSpareCheckToggled(bool checked);

private:
    // --- 基本参数组件 ---
    QComboBox* m_shapeCombo;       // 片型
    QSpinBox* m_countSpin;         // 数量
    QComboBox* m_modeCombo;        // 检测方式
    QSpinBox* m_intervalSpin;      // 间隔

    QCheckBox* m_sampleCheck;      // 是否留样
    QSpinBox* m_sampleCupSpin;     // 留样杯号
    QCheckBox* m_spareCheck;       // 是否接备料
    QSpinBox* m_spareCupSpin;      // 备料杯号

    // --- 物理指标组件 (重量) ---
    QDoubleSpinBox* m_weightStd;
    QDoubleSpinBox* m_weightUpDev;
    QDoubleSpinBox* m_weightLowDev;
    QDoubleSpinBox* m_weightUpLim;
    QDoubleSpinBox* m_weightLowLim;

    // --- 物理指标组件 (厚度) ---
    QDoubleSpinBox* m_thickStd;
    QDoubleSpinBox* m_thickUpDev;
    QDoubleSpinBox* m_thickLowDev;
    QDoubleSpinBox* m_thickUpLim;
    QDoubleSpinBox* m_thickLowLim;

    // --- 物理指标组件 (长度/直径) ---
    QDoubleSpinBox* m_lenStd;
    QDoubleSpinBox* m_lenUpDev;
    QDoubleSpinBox* m_lenLowDev;
    QDoubleSpinBox* m_lenUpLim;
    QDoubleSpinBox* m_lenLowLim;

    // --- 物理指标组件 (硬度) ---
    QDoubleSpinBox* m_hardStd;
    QDoubleSpinBox* m_hardUpDev;
    QDoubleSpinBox* m_hardLowDev;
    QDoubleSpinBox* m_hardUpLim;
    QDoubleSpinBox* m_hardLowLim;

    // --- 初始化函数 ---
    void setupUI();
    void initStyle();

    // 辅助：创建基本信息组
    QGroupBox* createBasicGroup();

    // 辅助：创建通用的物理指标组 (标题，单位，5个输出指针)
    QGroupBox* createToleranceGroup(const QString& title, const QString& unit,
        QDoubleSpinBox** std, QDoubleSpinBox** upDev,
        QDoubleSpinBox** lowDev, QDoubleSpinBox** upLim,
        QDoubleSpinBox** lowLim);

    // 辅助：创建下位机预留参数组
    QGroupBox* createPLCGroup();
};