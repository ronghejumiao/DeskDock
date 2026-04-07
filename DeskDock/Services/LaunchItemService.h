#pragma once

#include "Data/LaunchItemRepository.h"

class LaunchItemService
{
public:
    explicit LaunchItemService(LaunchItemRepository repository);

    QVector<Models::LaunchItem> getAll() const;
    std::optional<Models::LaunchItem> getById(const QUuid& id) const;
    bool upsert(const Models::LaunchItem& item) const;
    bool remove(const QUuid& id) const;

private:
    LaunchItemRepository repository;
};

