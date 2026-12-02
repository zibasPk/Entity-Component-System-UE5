#include <ecs/command_buffer.hpp>
#include <ecs/registry.hpp>
#include <ecs/scheduler.hpp>
#include <ecs/system_base.hpp>
#include <ecs/types.hpp>
#include <ecs/view.hpp>

#include <cmath>
#include <iostream>

namespace demo {

struct Position {
    float x = 0.f;
    float y = 0.f;
};
struct Velocity {
    float x = 0.f;
    float y = 0.f;
};
// Spawns a projectile at its own position every interval_seconds.
struct Spawner {
    float interval_seconds = 1.f;
    float seconds_since_spawn = 0.f;
};

// Entities further than this from the origin on either axis are destroyed.
constexpr float kWorldHalfSize = 3.f;

class SpawnerSystem : public ecs::ISystem {
public:
    void update(const ecs::SystemContext& context) override;
};

void SpawnerSystem::update(const ecs::SystemContext& context)
{
    auto view = context.registry.view<Spawner, Position>();
    view.each([&](ecs::Entity, Spawner& spawner, const Position& at) {
        spawner.seconds_since_spawn += context.delta_seconds;
        if (spawner.seconds_since_spawn < spawner.interval_seconds)
            return;
        spawner.seconds_since_spawn = 0.f;

        // Creating an entity inside each() is allowed, so it happens immediately.
        const ecs::Entity projectile = context.registry.create_entity();

        // Adding components is not: Position is one of this view's types, and adding it
        // directly could reallocate the pool being iterated and leave `at` dangling.
        // Recorded commands are applied by the Scheduler once this system returns.
        context.commands.add_component<Position>(projectile, at.x, at.y);
        context.commands.add_component<Velocity>(projectile, 0.f, 1.f);
    });
}

class MovementSystem : public ecs::ISystem {
public:
    void update(const ecs::SystemContext& context) override;
};

void MovementSystem::update(const ecs::SystemContext& context)
{
    const float delta_seconds = context.delta_seconds;
    auto view = context.registry.view<Position, Velocity>();
    view.each([&](ecs::Entity, Position& position, Velocity& velocity) {
        position.x += velocity.x * delta_seconds;
        position.y += velocity.y * delta_seconds;
    });
}

class DespawnSystem : public ecs::ISystem {
public:
    void update(const ecs::SystemContext& context) override;
};

void DespawnSystem::update(const ecs::SystemContext& context)
{
    auto view = context.registry.view<Position>();
    view.each([&](ecs::Entity entity, const Position& position) {
        // Destroying the current entity would be allowed directly, but recording every
        // structural change made during iteration is the habit that is never wrong.
        if (std::abs(position.x) > kWorldHalfSize || std::abs(position.y) > kWorldHalfSize) {
            std::cout << "Entity " << entity.index << " left the world\n";
            context.commands.destroy_entity(entity);
        }
    });
}

class PrintSystem : public ecs::ISystem {
public:
    void update(const ecs::SystemContext& context) override;
};

void PrintSystem::update(const ecs::SystemContext& context)
{
    auto view = context.registry.view<Position>();
    // Iteration order is the pool's storage order, walked backwards so removing the current
    // entity is safe. Destroying an entity moves the last one into its slot (swap-and-pop),
    // so the order changes over time: never rely on it.
    view.each([&](ecs::Entity entity, const Position& position) {
        std::cout << "Entity: " << entity.index << " ";
        std::cout << "Position: (" << position.x << "," << position.y << ")\n";
    });
}

} // namespace demo

int main()
{
    ecs::Registry registry{};
    ecs::Scheduler scheduler{};

    // Systems run in this order every frame; each one's recorded commands are applied
    // before the next one runs, so Movement already sees the projectiles Spawner made.
    scheduler.add_system<demo::SpawnerSystem>();
    scheduler.add_system<demo::MovementSystem>();
    scheduler.add_system<demo::DespawnSystem>();
    scheduler.add_system<demo::PrintSystem>();

    auto mover = registry.create_entity();
    auto rock = registry.create_entity();
    auto spawner = registry.create_entity();

    registry.add_component<demo::Position>(mover, demo::Position{0.f, 0.f});
    registry.add_component<demo::Velocity>(mover, demo::Velocity{1.f, 0.f});

    registry.add_component<demo::Position>(rock, demo::Position{0.f, 0.f});

    registry.add_component<demo::Position>(spawner, demo::Position{-1.f, 0.f});
    registry.add_component<demo::Spawner>(spawner, demo::Spawner{2.f, 0.f});

    // 1 second per frame keeps the printed numbers easy to read; a real game
    // would pass the measured frame time, e.g. 1.0f / 60.0f at 60 FPS.
    constexpr float kDeltaSeconds = 1.f;
    constexpr int kFrameCount = 6;

    for (int frame = 1; frame <= kFrameCount; ++frame) {
        std::cout << "--- frame " << frame << " ---\n";
        scheduler.update(registry, kDeltaSeconds);
    }
}
