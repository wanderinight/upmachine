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
#include <QToolButton>
#include <QParallelAnimationGroup>
#include <QPropertyAnimation>

// ========================================================
// 1. 自定义折叠控件类 (企业级折叠面板)
// ========================================================
class CollapsibleBox : public QWidget {
    Q_OBJECT
        Q_PROPERTY(int contentHeight READ contentHeight WRITE setContentHeight) // 用于动画的属性

public:
    explicit CollapsibleBox(const QString& title, QWidget* content, QWidget* parent = nullptr);

    // 获取内部状态
    bool isExpanded() const { return m_toggleBtn->isChecked(); }
    // 手动展开/折叠
    void setExpanded(bool expanded);

    int contentHeight() const { return m_contentHeight; }
    void setContentHeight(int h);

private slots:
    void onToggled(bool checked);

private:
    QToolButton* m_toggleBtn;       // 标题栏按钮
    QScrollArea* m_contentArea;     // 内容滚动区（用于裁剪高度）
    QWidget* m_contentWidget;       // 实际内容
    QParallelAnimationGroup* m_animGroup; // 动画组
    QPropertyAnimation* m_heightAnim;     // 高度动画
    int m_contentHeight = 0;        // 当前动态高度
};

// ========================================================
// 2. 主页面类
// ========================================================
class RecipePage : public QWidget
{
    Q_OBJECT

public:
    explicit RecipePage(QWidget* parent = nullptr);
    ~RecipePage();

private slots:
    void onSaveClicked();
    void onCancelClicked();
    void onSampleCheckToggled(bool checked);
    void onSpareCheckToggled(bool checked);

private:
    // --- 基本信息控件 ---
    QComboBox* m_shapeCombo;
    QSpinBox* m_countSpin;
    QComboBox* m_modeCombo;
    QSpinBox* m_intervalSpin;
    QCheckBox* m_sampleCheck;
    QSpinBox* m_sampleCupSpin;
    QCheckBox* m_spareCheck;
    QSpinBox* m_spareCupSpin;

    // --- 重量 ---
    QDoubleSpinBox* m_weightStd; QDoubleSpinBox* m_weightUpDev; QDoubleSpinBox* m_weightLowDev; QDoubleSpinBox* m_weightUpLim; QDoubleSpinBox* m_weightLowLim;
    // --- 厚度 ---
    QDoubleSpinBox* m_thickStd; QDoubleSpinBox* m_thickUpDev; QDoubleSpinBox* m_thickLowDev; QDoubleSpinBox* m_thickUpLim; QDoubleSpinBox* m_thickLowLim;
    // --- 长度 ---
    QDoubleSpinBox* m_lenStd; QDoubleSpinBox* m_lenUpDev; QDoubleSpinBox* m_lenLowDev; QDoubleSpinBox* m_lenUpLim; QDoubleSpinBox* m_lenLowLim;
    // --- 硬度 ---
    QDoubleSpinBox* m_hardStd; QDoubleSpinBox* m_hardUpDev; QDoubleSpinBox* m_hardLowDev; QDoubleSpinBox* m_hardUpLim; QDoubleSpinBox* m_hardLowLim;

    // --- UI构建函数 ---
    void setupUI();
    void initStyle();

    // 内容创建辅助函数 (返回 Widget 而不是 GroupBox)
    QWidget* createBasicInfoPanel();
    QWidget* createDetectionPanel();
    QWidget* createPLCPanel();

    // 创建指标组的辅助函数 (纯布局，不带边框)
    void addToleranceRow(QGridLayout* layout, int row, const QString& title, const QString& unit,
        QDoubleSpinBox** std, QDoubleSpinBox** upDev, QDoubleSpinBox** lowDev, QDoubleSpinBox** upLim, QDoubleSpinBox** lowLim);
};