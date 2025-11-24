#pragma once

#include "CollapsibleBox.h"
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
#include <QLineEdit>
#include <QJsonObject>
#include <QJsonDocument>
#include <QShowEvent>

// ========================================================
// 2. 主页面类
// ========================================================
class RecipePage : public QWidget
{
    Q_OBJECT

public:
    explicit RecipePage(QWidget* parent = nullptr);
    ~RecipePage();
    
    // 公开方法：打开配方（供外部调用）
    void openRecipe();
    
    // 公开方法：从文件路径加载配方（供外部调用，自动检测加密）
    bool loadRecipeFromFilePath(const QString& filePath);
    
    // 公开方法：新建配方（清空所有字段）
    void newRecipe();

protected:
    void showEvent(QShowEvent* event) override;

private slots:
    void onSaveClicked();
    void onCancelClicked();
    void onOpenRecipeClicked();
    void onSampleCheckToggled(bool checked);
    void onSpareCheckToggled(bool checked);

private:
    // --- 配方标识 ---
    QLineEdit* m_recipeNameEdit;      // 配方名称输入框
    QSpinBox* m_recipeIdSpin;         // 配方ID输入框
    
    // --- 基本信息控件 ---
    QComboBox* m_shapeCombo;
    QSpinBox* m_countSpin;
    QComboBox* m_modeCombo;
    QSpinBox* m_intervalSpin;
    QCheckBox* m_sampleCheck;
    QSpinBox* m_sampleCupSpin;
    QCheckBox* m_spareCheck;
    QSpinBox* m_spareCupSpin;
    
    // --- 文件保存相关 ---
    QString m_recipeDir;              // 配方文件保存目录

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
    
    // --- 数据序列化和文件操作 ---
    QJsonObject toJsonObject() const; // 将当前配方数据转换为JSON对象
    bool saveRecipeToFile(const QString& filePath, bool encrypt = false); // 保存配方到文件
    bool loadRecipeFromFile(const QString& filePath, bool encrypted = false); // 从文件加载配方（预留）
    
    // --- 加密接口（预留） ---
    static QByteArray encryptJson(const QByteArray& jsonData, const QString& key = ""); // 加密JSON数据
    static QByteArray decryptJson(const QByteArray& encryptedData, const QString& key = ""); // 解密JSON数据
};