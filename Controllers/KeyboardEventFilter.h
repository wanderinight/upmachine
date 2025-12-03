#pragma once

#include <QObject>

class VirtualKeyboard;

/**
 * @brief Event filter responsible for opening/closing the virtual keyboard.
 *
 * Splitting the logic out of main() makes it reusable in other contexts and
 * brings it under the controller layer of the MVC refactor.
 */
class KeyboardEventFilter : public QObject
{
    Q_OBJECT

public:
    explicit KeyboardEventFilter(VirtualKeyboard* keyboard, QObject* parent = nullptr);

protected:
    bool eventFilter(QObject* obj, QEvent* event) override;

private:
    VirtualKeyboard* m_keyboard;
};

