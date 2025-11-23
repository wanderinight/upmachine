#pragma once

#include <QWidget>
#include <QPushButton>
#include <QLineEdit>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPropertyAnimation>
#include <QGraphicsOpacityEffect>
#include <QMap>

/**
 * @brief 虚拟键盘组件
 * 
 * 为上位机提供触摸友好的虚拟键盘输入界面。
 * 支持字母、数字、符号输入，以及大小写切换。
 */
class VirtualKeyboard : public QWidget
{
    Q_OBJECT

public:
    explicit VirtualKeyboard(QWidget* parent = nullptr);
    ~VirtualKeyboard();

    // 显示/隐藏键盘
    void showKeyboard();
    void hideKeyboard();
    
    // 设置当前焦点控件
    void setTargetWidget(QWidget* widget);
    
    // 设置手动关闭抑制（防止立即重新弹出）
    void setManuallyClosed(bool closed);
    bool isManuallyClosed() const { return m_manuallyClosed; }
    
    // 获取键盘是否可见
    bool isKeyboardVisible() const { return m_isVisible; }
    
    // 标记正在使用键盘输入（防止在输入过程中隐藏键盘）
    void setInputActive(bool active);
    bool isInputActive() const { return m_inputActive; }

protected:
    void paintEvent(QPaintEvent* event) override;

private slots:
    void onKeyClicked();
    void onBackspaceClicked();
    void onEnterClicked();
    void onShiftClicked();
    void onSpaceClicked();
    void onModeClicked();  // 切换数字/符号模式
    void onCloseClicked(); // 关闭键盘

private:
    // UI初始化
    void setupUI();
    void initStyle();
    void createKeyboardLayout();
    
    // 按键创建辅助函数
    QPushButton* createKey(const QString& text, int width = 60);
    QPushButton* createSpecialKey(const QString& text, int width = 80);
    
    // 输入处理
    void sendKeyToTarget(const QString& text);
    void updateKeyLabels();  // 更新按键标签（大小写切换）
    
    // 成员变量
    QWidget* m_targetWidget;        // 当前焦点控件
    QGridLayout* m_keyLayout;       // 键盘布局
    QWidget* m_keyboardWidget;      // 键盘容器
    
    // 按键映射
    QList<QPushButton*> m_letterKeys;  // 字母键列表
    QPushButton* m_shiftKey;           // Shift键
    QPushButton* m_modeKey;            // 模式切换键
    QPushButton* m_backspaceKey;       // 退格键
    QPushButton* m_enterKey;           // 回车键
    QPushButton* m_spaceKey;           // 空格键
    QPushButton* m_closeKey;           // 关闭键
    
    // 状态
    bool m_isVisible;                  // 键盘是否可见
    bool m_isShiftPressed;             // Shift是否按下（大写模式）
    bool m_isNumericMode;              // 是否为数字/符号模式
    bool m_manuallyClosed;             // 用户是否手动关闭键盘
    bool m_inputActive;                // 是否正在使用键盘输入
    
    // 动画
    QPropertyAnimation* m_showAnimation;
    QPropertyAnimation* m_hideAnimation;
};
