#include "Controllers/KeyboardEventFilter.h"

#include <QApplication>
#include <QDoubleSpinBox>
#include <QEvent>
#include <QLineEdit>
#include <QSpinBox>
#include <QTimer>
#include <QWidget>

#include "Views/Common/VirtualKeyboard.h"

KeyboardEventFilter::KeyboardEventFilter(VirtualKeyboard* keyboard, QObject* parent)
    : QObject(parent)
    , m_keyboard(keyboard)
{
}

bool KeyboardEventFilter::eventFilter(QObject* obj, QEvent* event)
{
    QWidget* widget = qobject_cast<QWidget*>(obj);
    if (!widget) {
        return false;
    }

    QLineEdit* lineEdit = qobject_cast<QLineEdit*>(widget);
    QSpinBox* spinBox = qobject_cast<QSpinBox*>(widget);
    QDoubleSpinBox* doubleSpinBox = qobject_cast<QDoubleSpinBox*>(widget);

    const bool isInputWidget = lineEdit || spinBox || doubleSpinBox;
    if (!isInputWidget) {
        return false;
    }

    const auto isReadOnlyWidget = [](auto* inputWidget) {
        return inputWidget && inputWidget->isReadOnly();
    };

    if (isReadOnlyWidget(lineEdit) || isReadOnlyWidget(spinBox) || isReadOnlyWidget(doubleSpinBox)) {
        return false;
    }

    if (event->type() == QEvent::MouseButtonPress) {
        m_keyboard->setManuallyClosed(false);
        m_keyboard->setTargetWidget(widget);
        m_keyboard->showKeyboard();
        return false;
    }

    if (event->type() == QEvent::FocusIn) {
        if (m_keyboard->isManuallyClosed()) {
            return false;
        }

        if (m_keyboard->isKeyboardVisible() && m_keyboard->isInputActive()) {
            m_keyboard->setTargetWidget(widget);
            return false;
        }

        m_keyboard->setTargetWidget(widget);
        m_keyboard->showKeyboard();
    } else if (event->type() == QEvent::FocusOut) {
        QTimer::singleShot(150, this, [this, widget]() {
            if (m_keyboard->isInputActive()) {
                if (widget && widget->isVisible() && widget->isEnabled()) {
                    widget->setFocus();
                }
                return;
            }

            if (m_keyboard->isKeyboardVisible() && widget) {
                QWidget* focusWidget = QApplication::focusWidget();
                if (focusWidget == widget) {
                    return;
                }
            }

            QWidget* focusWidget = QApplication::focusWidget();
            QLineEdit* focusLineEdit = qobject_cast<QLineEdit*>(focusWidget);
            QSpinBox* focusSpinBox = qobject_cast<QSpinBox*>(focusWidget);
            QDoubleSpinBox* focusDoubleSpinBox = qobject_cast<QDoubleSpinBox*>(focusWidget);

            bool isFocusOnInput = focusLineEdit || focusSpinBox || focusDoubleSpinBox;
            if (isFocusOnInput) {
                const bool isReadOnly = (focusLineEdit && focusLineEdit->isReadOnly()) ||
                                        (focusSpinBox && focusSpinBox->isReadOnly()) ||
                                        (focusDoubleSpinBox && focusDoubleSpinBox->isReadOnly());

                if (isReadOnly) {
                    isFocusOnInput = false;
                }
            }

            if (!isFocusOnInput) {
                m_keyboard->hideKeyboard();
            }
        });
    }

    return false;
}

