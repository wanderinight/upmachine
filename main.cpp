#include "PharmQCS.h"
#include "LicenseDialog.h"
#include "LoginDialog.h"
#include "DatabaseManager.h"
#include "DeviceLock.h"
#include "VirtualKeyboard.h"
#include <QApplication>
#include <QDebug>
#include <QMessageBox>
#include <QLineEdit>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QEvent>
#include <QTimer>

/**
 * @brief 键盘事件过滤器
 * 
 * 监听所有输入控件的焦点事件，自动显示/隐藏虚拟键盘
 */
class KeyboardEventFilter : public QObject
{
public:
    KeyboardEventFilter(VirtualKeyboard* keyboard, QObject* parent = nullptr)
        : QObject(parent), m_keyboard(keyboard)
    {}
    
protected:
    bool eventFilter(QObject* obj, QEvent* event) override
    {
        // 检查是否为输入控件
        QWidget* widget = qobject_cast<QWidget*>(obj);
        if (!widget) {
            return false;
        }
        
        // 检查是否为输入控件
        QLineEdit* lineEdit = qobject_cast<QLineEdit*>(widget);
        QSpinBox* spinBox = qobject_cast<QSpinBox*>(widget);
        QDoubleSpinBox* doubleSpinBox = qobject_cast<QDoubleSpinBox*>(widget);
        
        bool isInputWidget = lineEdit || spinBox || doubleSpinBox;
        
        if (!isInputWidget) {
            return false;
        }
        
        // 检查是否为只读控件，只读控件不触发键盘
        if (lineEdit && lineEdit->isReadOnly()) {
            return false;
        }
        if (spinBox && spinBox->isReadOnly()) {
            return false;
        }
        if (doubleSpinBox && doubleSpinBox->isReadOnly()) {
            return false;
        }
        
        // 处理鼠标点击事件 - 用户主动点击输入框
        if (event->type() == QEvent::MouseButtonPress) {
            // 用户主动点击输入框，清除手动关闭标志并立即显示键盘
            m_keyboard->setManuallyClosed(false);
            m_keyboard->setTargetWidget(widget);
            m_keyboard->showKeyboard();
            // 不拦截事件，让控件正常获取焦点
            return false;
        }
        
        // 处理焦点事件
        if (event->type() == QEvent::FocusIn) {
            // 如果用户刚手动关闭键盘，不要自动弹出
            // 但如果是通过鼠标点击进来的，键盘已经显示了
            if (m_keyboard->isManuallyClosed()) {
                return false;
            }
            
            // 如果键盘已经可见且目标控件相同，不重复显示（避免闪烁）
            if (m_keyboard->isKeyboardVisible() && m_keyboard->isInputActive()) {
                // 正在输入中，只更新目标控件，不重新显示
                m_keyboard->setTargetWidget(widget);
                return false;
            }
            
            // 输入控件获取焦点，显示键盘
            m_keyboard->setTargetWidget(widget);
            m_keyboard->showKeyboard();
        }
        else if (event->type() == QEvent::FocusOut) {
            // 输入控件失去焦点，延迟隐藏键盘
            // 使用QTimer延迟，避免在控件间切换时闪烁
            QTimer::singleShot(150, this, [this, widget]() {
                // 关键：如果正在使用键盘输入，不隐藏键盘
                if (m_keyboard->isInputActive()) {
                    // 确保输入框重新获得焦点
                    if (widget && widget->isVisible() && widget->isEnabled()) {
                        widget->setFocus();
                    }
                    return;
                }
                
                // 如果键盘可见且目标控件还存在，先检查焦点是否恢复
                if (m_keyboard->isKeyboardVisible() && widget) {
                    // 检查焦点是否已经恢复到目标控件
                    QWidget* focusWidget = QApplication::focusWidget();
                    if (focusWidget == widget) {
                        // 焦点已恢复，不隐藏键盘
                        return;
                    }
                }
                
                // 检查当前焦点是否仍在输入控件上
                QWidget* focusWidget = QApplication::focusWidget();
                
                // 检查是否为输入控件
                QLineEdit* focusLineEdit = qobject_cast<QLineEdit*>(focusWidget);
                QSpinBox* focusSpinBox = qobject_cast<QSpinBox*>(focusWidget);
                QDoubleSpinBox* focusDoubleSpinBox = qobject_cast<QDoubleSpinBox*>(focusWidget);
                
                bool isFocusOnInput = focusLineEdit || focusSpinBox || focusDoubleSpinBox;
                
                // 如果焦点在输入控件上，还要检查是否为只读
                if (isFocusOnInput) {
                    bool isReadOnly = (focusLineEdit && focusLineEdit->isReadOnly()) ||
                                     (focusSpinBox && focusSpinBox->isReadOnly()) ||
                                     (focusDoubleSpinBox && focusDoubleSpinBox->isReadOnly());
                    
                    if (isReadOnly) {
                        isFocusOnInput = false;  // 只读控件不算
                    }
                }
                
                // 如果焦点不在输入控件上，才隐藏键盘
                if (!isFocusOnInput) {
                    m_keyboard->hideKeyboard();
                }
            });
        }
        
        return false;  // 不拦截事件，继续传播
    }
    
private:
    VirtualKeyboard* m_keyboard;
};



int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    
    // 创建虚拟键盘实例
    VirtualKeyboard* virtualKeyboard = new VirtualKeyboard();
    
    // 安装全局事件过滤器
    KeyboardEventFilter* keyboardFilter = new KeyboardEventFilter(virtualKeyboard, &app);
    app.installEventFilter(keyboardFilter);
    
    // Step 1: Check license authorization
    if (!LicenseDialog::checkLicense()) {
        // Display license dialog
        LicenseDialog licenseDialog;
        licenseDialog.showFullScreen();
        licenseDialog.setWindowState(Qt::WindowFullScreen | Qt::WindowActive);
        licenseDialog.activateWindow();
        licenseDialog.raise();
        
        // If user closes dialog (theoretically won't happen because closing is disabled), exit program
        if (licenseDialog.exec() != QDialog::Accepted) {
            qDebug() << "License verification failed or cancelled";
            return 1;
        }
    }
    
    // Step 2: Initialize database
    DatabaseManager dbManager;
    if (!dbManager.initDatabase()) {
        QMessageBox::critical(nullptr, "Database Error", 
            "Failed to initialize database. Please check permissions and try again.");
        return 1;
    }
    
    // Step 3: Show login dialog
    LoginDialog loginDialog(&dbManager);
    loginDialog.showFullScreen();
    loginDialog.setWindowState(Qt::WindowFullScreen | Qt::WindowActive);
    loginDialog.activateWindow();
    loginDialog.raise();
    
    if (loginDialog.exec() != QDialog::Accepted) {
        qDebug() << "Login cancelled or failed";
        return 1;
    }
    
    // Get logged in user information
    UserInfo userInfo = loginDialog.getLoggedInUser();
    qDebug() << "User logged in:" << userInfo.username 
             << "Real name:" << userInfo.realName
             << "Roles:" << userInfo.roleNames.join(", ");
    
    // Step 4: Start main application
    PharmQCS window;
    window.setUserInfo(userInfo);
    // PharmQCS constructor already calls showFullScreen(), window will automatically display fullscreen
    
    return app.exec();
}
