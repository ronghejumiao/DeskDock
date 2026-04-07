#include "Services/LaunchItemService.h"

LaunchItemService::LaunchItemService(LaunchItemRepository repository)
    : repository(std::move(repository))
{
}

QVector<Models::LaunchItem> LaunchItemService::getAll() const
{
    return repository.getAll();
}

std::optional<Models::LaunchItem> LaunchItemService::getById(const QUuid& id) const
{
    return repository.getById(id);
}

bool LaunchItemService::upsert(const Models::LaunchItem& item) const
{
    return repository.upsert(item);
}

bool LaunchItemService::remove(const QUuid& id) const
{
    return repository.remove(id);
}

