#include "VirtualKeyboard.h"
#include <QApplication>
#include <QPainter>
#include <QKeyEvent>
#include <QLineEdit>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QScreen>
#include <QGuiApplication>
#include <QTimer>
#include <QWindow>

VirtualKeyboard::VirtualKeyboard(QWidget* parent)
    : QWidget(parent)
    , m_targetWidget(nullptr)
    , m_isVisible(false)
    , m_isShiftPressed(false)
    , m_isNumericMode(false)
    , m_manuallyClosed(false)
    , m_inputActive(false)
{
    // 设置窗口属性：无边框、置顶
    // 使用 Qt::Window 而不是 Qt::Tool，以获得更好的层级控制
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    setAttribute(Qt::WA_ShowWithoutActivating);  // 显示时不激活，避免抢夺焦点
    setAttribute(Qt::WA_TranslucentBackground, false);
    
    // 关键：虚拟键盘窗口本身也不要获取焦点
    setFocusPolicy(Qt::NoFocus);
    
    setupUI();
    initStyle();
    
    // 初始化动画
    m_showAnimation = new QPropertyAnimation(this, "geometry");
    m_showAnimation->setDuration(200);
    m_showAnimation->setEasingCurve(QEasingCurve::OutQuad);
    
    m_hideAnimation = new QPropertyAnimation(this, "geometry");
    m_hideAnimation->setDuration(200);
    m_hideAnimation->setEasingCurve(QEasingCurve::InQuad);
    
    connect(m_hideAnimation, &QPropertyAnimation::finished, this, &QWidget::hide);
}

VirtualKeyboard::~VirtualKeyboard()
{
}

void VirtualKeyboard::setupUI()
{
    // 主布局
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(8);
    
    // 键盘容器
    m_keyboardWidget = new QWidget(this);
    m_keyboardWidget->setFocusPolicy(Qt::NoFocus);  // 关键：容器也不要获取焦点
    m_keyLayout = new QGridLayout(m_keyboardWidget);
    m_keyLayout->setSpacing(6);
    m_keyLayout->setContentsMargins(8, 8, 8, 8);
    
    createKeyboardLayout();
    
    mainLayout->addWidget(m_keyboardWidget);
    
    // 设置固定大小
    setFixedSize(900, 320);
}

void VirtualKeyboard::createKeyboardLayout()
{
    // 第一行：数字键 1-0 + 退格 + 关闭
    QStringList row1 = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "0"};
    for (int i = 0; i < row1.size(); ++i) {
        QPushButton* btn = createKey(row1[i]);
        m_keyLayout->addWidget(btn, 0, i);
    }
    
    // 退格键
    m_backspaceKey = createSpecialKey("←", 90);
    connect(m_backspaceKey, &QPushButton::clicked, this, &VirtualKeyboard::onBackspaceClicked);
    m_keyLayout->addWidget(m_backspaceKey, 0, 10);
    
    // 关闭键
    m_closeKey = createSpecialKey("×", 60);
    m_closeKey->setObjectName("closeKey");
    connect(m_closeKey, &QPushButton::clicked, this, &VirtualKeyboard::onCloseClicked);
    m_keyLayout->addWidget(m_closeKey, 0, 11);
    
    // 第二行：QWERTYUIOP
    QStringList row2 = {"q", "w", "e", "r", "t", "y", "u", "i", "o", "p"};
    for (int i = 0; i < row2.size(); ++i) {
        QPushButton* btn = createKey(row2[i]);
        m_letterKeys.append(btn);
        m_keyLayout->addWidget(btn, 1, i + 1);
    }
    
    // 第三行：ASDFGHJKL
    QStringList row3 = {"a", "s", "d", "f", "g", "h", "j", "k", "l"};
    for (int i = 0; i < row3.size(); ++i) {
        QPushButton* btn = createKey(row3[i]);
        m_letterKeys.append(btn);
        m_keyLayout->addWidget(btn, 2, i + 1);
    }
    
    // Enter键
    m_enterKey = createSpecialKey("Enter", 120);
    connect(m_enterKey, &QPushButton::clicked, this, &VirtualKeyboard::onEnterClicked);
    m_keyLayout->addWidget(m_enterKey, 2, 10, 1, 2);
    
    // 第四行：Shift + ZXCVBNM
    m_shiftKey = createSpecialKey("↑", 80);
    m_shiftKey->setCheckable(true);
    connect(m_shiftKey, &QPushButton::clicked, this, &VirtualKeyboard::onShiftClicked);
    m_keyLayout->addWidget(m_shiftKey, 3, 0);
    
    QStringList row4 = {"z", "x", "c", "v", "b", "n", "m"};
    for (int i = 0; i < row4.size(); ++i) {
        QPushButton* btn = createKey(row4[i]);
        m_letterKeys.append(btn);
        m_keyLayout->addWidget(btn, 3, i + 2);
    }
    
    // 特殊符号
    QPushButton* dotBtn = createKey(".");
    m_keyLayout->addWidget(dotBtn, 3, 9);
    
    QPushButton* minusBtn = createKey("-");
    m_keyLayout->addWidget(minusBtn, 3, 10);
    
    QPushButton* underscoreBtn = createKey("_");
    m_keyLayout->addWidget(underscoreBtn, 3, 11);
    
    // 第五行：模式切换 + 空格
    m_modeKey = createSpecialKey("123", 100);
    connect(m_modeKey, &QPushButton::clicked, this, &VirtualKeyboard::onModeClicked);
    m_keyLayout->addWidget(m_modeKey, 4, 0, 1, 2);
    
    m_spaceKey = createSpecialKey("Space", 480);
    connect(m_spaceKey, &QPushButton::clicked, this, &VirtualKeyboard::onSpaceClicked);
    m_keyLayout->addWidget(m_spaceKey, 4, 2, 1, 8);
    
    // @ 和 .com 键（常用于邮箱等）
    QPushButton* atBtn = createKey("@");
    m_keyLayout->addWidget(atBtn, 4, 10);
    
    QPushButton* comBtn = createSpecialKey(".com", 80);
    m_keyLayout->addWidget(comBtn, 4, 11);
}

QPushButton* VirtualKeyboard::createKey(const QString& text, int width)
{
    QPushButton* btn = new QPushButton(text, this);
    btn->setFixedSize(width, 55);
    btn->setFocusPolicy(Qt::NoFocus);  // 关键：不获取焦点，保证输入框焦点不丢失
    btn->setProperty("keyValue", text);
    connect(btn, &QPushButton::clicked, this, &VirtualKeyboard::onKeyClicked);
    return btn;
}

QPushButton* VirtualKeyboard::createSpecialKey(const QString& text, int width)
{
    QPushButton* btn = new QPushButton(text, this);
    btn->setFixedSize(width, 55);
    btn->setFocusPolicy(Qt::NoFocus);  // 关键：不获取焦点
    btn->setObjectName("specialKey");
    btn->setProperty("keyValue", text);
    return btn;
}

void VirtualKeyboard::initStyle()
{
    QString qss = R"(
        VirtualKeyboard {
            background-color: #2d2d2d;
            border: 2px solid #1a1a1a;
            border-radius: 8px;
        }
        
        QPushButton {
            background-color: #3a3a3a;
            color: white;
            border: 1px solid #4a4a4a;
            border-radius: 6px;
            font-size: 16px;
            font-weight: 600;
        }
        
        QPushButton:hover {
            background-color: #4a4a4a;
            border-color: #1890FF;
        }
        
        QPushButton:pressed {
            background-color: #1890FF;
            border-color: #096DD9;
        }
        
        QPushButton:checked {
            background-color: #1890FF;
            border-color: #096DD9;
        }
        
        QPushButton#specialKey {
            background-color: #404040;
            font-size: 14px;
        }
        
        QPushButton#specialKey:hover {
            background-color: #505050;
        }
        
        QPushButton#specialKey:pressed {
            background-color: #1890FF;
        }
        
        QPushButton#closeKey {
            background-color: #FF4D4F;
            font-size: 20px;
            font-weight: bold;
        }
        
        QPushButton#closeKey:hover {
            background-color: #FF7875;
        }
        
        QPushButton#closeKey:pressed {
            background-color: #D9363E;
        }
    )";
    setStyleSheet(qss);
}

void VirtualKeyboard::showKeyboard()
{
    if (m_isVisible) {
        // 键盘已经显示，确保它在正确位置并提升层级
        raise();
        return;
    }
    
    // 确保窗口已创建（获得 windowHandle）
    // 这对于模态对话框（QDialog::exec()）场景特别重要
    if (!windowHandle()) {
        create();  // 强制创建原生窗口
    }
    
    // 获取屏幕尺寸
    QScreen* screen = QGuiApplication::primaryScreen();
    if (!screen) {
        return;
    }
    
    QRect screenGeometry = screen->geometry();
    int x = (screenGeometry.width() - width()) / 2;
    int y = screenGeometry.height() - height() - 10;  // 底部留10px边距
    
    // 设置初始位置（屏幕下方隐藏）
    QRect startGeometry(x, screenGeometry.height(), width(), height());
    QRect endGeometry(x, y, width(), height());
    
    // 先标记为可见，防止重复调用
    m_isVisible = true;
    
    setGeometry(startGeometry);
    show();
    raise();
    
    // 动画显示
    m_showAnimation->setStartValue(startGeometry);
    m_showAnimation->setEndValue(endGeometry);
    m_showAnimation->start();
}

void VirtualKeyboard::hideKeyboard()
{
    if (!m_isVisible) {
        return;
    }
    
    QScreen* screen = QGuiApplication::primaryScreen();
    if (!screen) {
        hide();
        m_isVisible = false;
        return;
    }
    
    QRect screenGeometry = screen->geometry();
    QRect currentGeometry = geometry();
    QRect endGeometry(currentGeometry.x(), screenGeometry.height(), width(), height());
    
    // 动画隐藏
    m_hideAnimation->setStartValue(currentGeometry);
    m_hideAnimation->setEndValue(endGeometry);
    m_hideAnimation->start();
    
    m_isVisible = false;
}

void VirtualKeyboard::setTargetWidget(QWidget* widget)
{
    m_targetWidget = widget;
    
    // 设置瞬态父窗口，确保键盘显示在目标窗口之上
    if (m_targetWidget && m_targetWidget->window()) {
        QWidget* targetWindow = m_targetWidget->window();
        
        // 确保虚拟键盘有 windowHandle
        if (!this->windowHandle()) {
            this->create();  // 创建虚拟键盘的窗口句柄
        }
        
        // 对于模态对话框，它应该已经有 windowHandle（因为 exec() 会显示它）
        // 我们只需检查并设置 transientParent
        if (this->windowHandle() && targetWindow->windowHandle()) {
            this->windowHandle()->setTransientParent(targetWindow->windowHandle());
        }
    }
}

void VirtualKeyboard::setManuallyClosed(bool closed)
{
    m_manuallyClosed = closed;
}

void VirtualKeyboard::onKeyClicked()
{
    QPushButton* btn = qobject_cast<QPushButton*>(sender());
    if (!btn) {
        return;
    }
    
    // 标记正在输入，防止键盘被隐藏
    m_inputActive = true;
    
    QString keyValue = btn->property("keyValue").toString();
    
    // 如果Shift按下，转换为大写
    if (m_isShiftPressed && keyValue.length() == 1 && keyValue[0].isLetter()) {
        keyValue = keyValue.toUpper();
        // 单次Shift按下后自动取消
        m_shiftKey->setChecked(false);
        m_isShiftPressed = false;
    }
    
    sendKeyToTarget(keyValue);
    
    // 关键：延迟恢复输入框焦点，确保能够连续输入
    // 使用单次定时器，避免在事件处理过程中立即设置焦点导致的冲突
    if (m_targetWidget) {
        QTimer::singleShot(20, this, [this]() {
            if (m_targetWidget && m_targetWidget->isVisible() && m_targetWidget->isEnabled()) {
                m_targetWidget->setFocus();
            }
            // 延迟清除输入活动标志，给足够时间让焦点恢复
            QTimer::singleShot(100, this, [this]() {
                m_inputActive = false;
            });
        });
    } else {
        m_inputActive = false;
    }
}

void VirtualKeyboard::onBackspaceClicked()
{
    if (!m_targetWidget) {
        return;
    }
    
    // 标记正在输入，防止键盘被隐藏
    m_inputActive = true;
    
    // 发送Backspace按键事件
    QKeyEvent* pressEvent = new QKeyEvent(QEvent::KeyPress, Qt::Key_Backspace, Qt::NoModifier);
    QKeyEvent* releaseEvent = new QKeyEvent(QEvent::KeyRelease, Qt::Key_Backspace, Qt::NoModifier);
    
    QApplication::postEvent(m_targetWidget, pressEvent);
    QApplication::postEvent(m_targetWidget, releaseEvent);
    
    // 关键：延迟恢复输入框焦点，确保能够连续删除
    if (m_targetWidget) {
        QTimer::singleShot(20, this, [this]() {
            if (m_targetWidget && m_targetWidget->isVisible() && m_targetWidget->isEnabled()) {
                m_targetWidget->setFocus();
            }
            // 延迟清除输入活动标志
            QTimer::singleShot(100, this, [this]() {
                m_inputActive = false;
            });
        });
    } else {
        m_inputActive = false;
    }
}

void VirtualKeyboard::onEnterClicked()
{
    if (!m_targetWidget) {
        return;
    }
    
    // 发送Enter按键事件
    QKeyEvent* pressEvent = new QKeyEvent(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier);
    QKeyEvent* releaseEvent = new QKeyEvent(QEvent::KeyRelease, Qt::Key_Return, Qt::NoModifier);
    
    QApplication::postEvent(m_targetWidget, pressEvent);
    QApplication::postEvent(m_targetWidget, releaseEvent);
}

void VirtualKeyboard::onShiftClicked()
{
    m_isShiftPressed = m_shiftKey->isChecked();
    updateKeyLabels();
}

void VirtualKeyboard::onSpaceClicked()
{
    // 标记正在输入，防止键盘被隐藏
    m_inputActive = true;
    
    sendKeyToTarget(" ");
    
    // 关键：延迟恢复输入框焦点
    if (m_targetWidget) {
        QTimer::singleShot(20, this, [this]() {
            if (m_targetWidget && m_targetWidget->isVisible() && m_targetWidget->isEnabled()) {
                m_targetWidget->setFocus();
            }
            // 延迟清除输入活动标志
            QTimer::singleShot(100, this, [this]() {
                m_inputActive = false;
            });
        });
    } else {
        m_inputActive = false;
    }
}

void VirtualKeyboard::onModeClicked()
{
    m_isNumericMode = !m_isNumericMode;
    
    if (m_isNumericMode) {
        m_modeKey->setText("ABC");
        // 可以在这里切换到数字/符号布局
        // 当前简化实现，只改变按钮文本
    } else {
        m_modeKey->setText("123");
    }
}

void VirtualKeyboard::onCloseClicked()
{
    // 手动关闭键盘
    m_manuallyClosed = true;  // 设置手动关闭标志
    hideKeyboard();
    
    // 2秒后清除标志，允许再次自动弹出（用户主动点击会立即清除）
    QTimer::singleShot(2000, this, [this]() {
        m_manuallyClosed = false;
    });
}

void VirtualKeyboard::sendKeyToTarget(const QString& text)
{
    if (!m_targetWidget) {
        return;
    }
    
    // 尝试直接设置文本到QLineEdit
    QLineEdit* lineEdit = qobject_cast<QLineEdit*>(m_targetWidget);
    if (lineEdit) {
        lineEdit->insert(text);
        return;
    }
    
    // 对于其他控件，发送按键事件
    for (QChar ch : text) {
        Qt::Key key = static_cast<Qt::Key>(ch.unicode());
        
        QKeyEvent* pressEvent = new QKeyEvent(QEvent::KeyPress, key, Qt::NoModifier, text);
        QKeyEvent* releaseEvent = new QKeyEvent(QEvent::KeyRelease, key, Qt::NoModifier, text);
        
        QApplication::postEvent(m_targetWidget, pressEvent);
        QApplication::postEvent(m_targetWidget, releaseEvent);
    }
}

void VirtualKeyboard::updateKeyLabels()
{
    // 更新字母键的大小写显示
    for (QPushButton* btn : m_letterKeys) {
        QString keyValue = btn->property("keyValue").toString();
        if (m_isShiftPressed) {
            btn->setText(keyValue.toUpper());
        } else {
            btn->setText(keyValue.toLower());
        }
    }
}

void VirtualKeyboard::paintEvent(QPaintEvent* event)
{
    QWidget::paintEvent(event);
}

void VirtualKeyboard::setInputActive(bool active)
{
    m_inputActive = active;
}
