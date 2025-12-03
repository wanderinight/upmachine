#pragma once

#include <QWidget>

/**
 * @brief Common base for all UI widgets in the MVC hierarchy.
 *
 * The base view offers a single helper to simplify wiring controllers later.
 * Additional shared styling or animation helpers can be centralized here.
 */
class BaseView : public QWidget
{
    Q_OBJECT

public:
    explicit BaseView(QWidget* parent = nullptr) : QWidget(parent) {}
    ~BaseView() override = default;
};

