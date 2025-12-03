#pragma once

#include <QObject>

/**
 * @brief Base class for all data models in the MVC architecture.
 *
 * The class currently only derives from QObject so that every model can
 * participate in Qt's signal/slot system when required. Additional shared
 * behavior (validation hooks, change tracking, etc.) can be promoted here
 * as the project evolves.
 */
class BaseModel : public QObject
{
    Q_OBJECT

public:
    explicit BaseModel(QObject* parent = nullptr) : QObject(parent) {}
    ~BaseModel() override = default;
};

