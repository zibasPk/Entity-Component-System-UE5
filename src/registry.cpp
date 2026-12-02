#include <ecs/registry.hpp>

#include <cstddef>

namespace ecs {

Entity Registry::create_entity()
{
    Entity new_entity = manager_.create_entity();
    return new_entity;
}

bool Registry::destroy_entity(Entity entity)
{
    if (!manager_.is_alive(entity))
        return false;

    manager_.destroy_entity(entity);

    for (auto& record : component_pools_) {
        record.pool->erase(entity);
    }

    return true;
}

bool Registry::is_alive(Entity entity) const noexcept
{
    return manager_.is_alive(entity);
}

std::optional<ComponentIndex> Registry::find_index(ComponentTypeId id) const noexcept
{
    std::optional<ComponentIndex> index = std::nullopt;
    for (std::size_t i = 0; i < component_pools_.size(); ++i) {
        auto& record = component_pools_[i];
        if (record.type_id == id) {
            index = static_cast<ComponentIndex>(i);
            break;
        }
    }
    return index;
}
} // namespace ecs
