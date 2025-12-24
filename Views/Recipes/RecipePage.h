#pragma once

#include "Views/Common/CollapsibleBox.h"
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
#include <QLabel>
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
    
    // 公开方法：从文件路径加载配方（供外部调用，自动检测加密）
    bool loadRecipeFromFilePath(const QString& filePath);
    
    // 公开方法：新建配方（清空所有字段）
    void newRecipe();
    bool restoreLastLoadedRecipe();
    bool hasLastLoadedRecipe() const { return !m_lastLoadedRecipePath.isEmpty(); }
    
    // 公开方法：获取配方数据的JSON对象（供报告生成使用）
    QJsonObject getRecipeDataForReport() const { return toJsonObject(); }

protected:
    void showEvent(QShowEvent* event) override;

private slots:
    void onSaveClicked();
    void onModifyClicked();
    void onCancelClicked();
    void onSampleCheckToggled(bool checked);
    void onSpareCheckToggled(bool checked);

public slots:
    void onPrintRecipeClicked();

signals:
    void requestPrintRecipe();

private:
    // --- 配方标题显示 ---
    QLabel* m_titleProductLabel;      // 页面顶部产品名称显示
    QLabel* m_titleRecipeLabel;       // 页面顶部配方名称显示
    QLabel* m_titleStatusLabel;       // 页面顶部状态显示（新增/编辑）
    
    // --- 配方标识 ---
    QLineEdit* m_recipeNameEdit;      // 配方名称输入框
    QLineEdit* m_productNameEdit;     // 产品名称输入框
    int m_recipeId;                   // 配方ID（系统自动分配）
    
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
    QString m_lastLoadedRecipePath;   // 最近一次加载的配方路径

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

    // 设置面板及其子控件的只读状态（用于锁定状态时防止虚拟键盘弹出）
    void setReadOnlyForChildren(QWidget* parent, bool readOnly);

    // --- 数据序列化和文件操作 ---
    QJsonObject toJsonObject() const; // 将当前配方数据转换为JSON对象
    bool saveRecipeToFile(const QString& filePath, bool encrypt = false); // 保存配方到文件
    bool loadRecipeFromFile(const QString& filePath, bool encrypted = false); // 从文件加载配方（预留）
    int generateUniqueRecipeId() const; // 生成唯一的配方ID
    void updateTitleLabels(); // 更新页面顶部的标题显示
    
    // --- 加密接口（预留） ---
    static QByteArray encryptJson(const QByteArray& jsonData, const QString& key = ""); // 加密JSON数据
    static QByteArray decryptJson(const QByteArray& encryptedData, const QString& key = ""); // 解密JSON数据

    // --- 编辑模式控制 ---
    bool m_isEditing;                 // 当前是否处于编辑模式
    QPushButton* m_btnModify;         // 修改按钮
    QPushButton* m_btnSave;           // 保存按钮
    QWidget* m_detectionPanel;        // 检测参数面板
    QWidget* m_plcPanel;              // PLC参数面板

    void updateEditState(bool editable, bool isNewRecipe = false); // 更新页面编辑状态
};