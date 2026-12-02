#pragma once
#include <ecs/config.hpp>
#include <ecs/types.hpp>

#include <cstdint>
#include <stack>
#include <vector>

namespace ecs {
struct RecordSlot {
    Generation generation;
    bool is_alive;
};

class ECS_API EntityManager {
public:
    // disables copy and move
    EntityManager(const EntityManager&) = delete;
    EntityManager& operator=(const EntityManager&) = delete;
    EntityManager(EntityManager&&) = delete;
    EntityManager& operator=(EntityManager&&) = delete;

    EntityManager();

    std::uint32_t alive_count() const noexcept;
    bool is_alive(Entity to_check) const noexcept;
    Entity create_entity();
    bool destroy_entity(Entity to_destroy);

private:
    std::uint32_t alive_count_ = 0;
    std::vector<RecordSlot> entity_records_;
    std::stack<EntityIndex> free_indices_;
};
} // namespace ecs
