#pragma once

#include "Models/Widget.h"
#include <QSqlDatabase>
#include <QVector>
#include <optional>

class WidgetRepository
{
public:
    explicit WidgetRepository(QSqlDatabase db);

    QVector<Models::Widget> getByContainerId(const QUuid& containerId) const;
    std::optional<Models::Widget> getById(const QUuid& id) const;
    bool upsert(const Models::Widget& widget) const;
    bool remove(const QUuid& id) const;
    bool removeByContainerId(const QUuid& containerId) const;

private:
    QSqlDatabase db;
};

