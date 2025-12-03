#pragma once

#include <QObject>

/**
 * @brief Shared base for all controllers.
 *
 * Having a dedicated base class simplifies enforcing a consistent lifecycle for
 * controller objects (initialization, teardown, dependency injection, etc.).
 */
class BaseController : public QObject
{
    Q_OBJECT

public:
    explicit BaseController(QObject* parent = nullptr) : QObject(parent) {}
    ~BaseController() override = default;
};

