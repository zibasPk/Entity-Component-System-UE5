#include <ecs/registry.hpp>
#include <ecs/scheduler.hpp>
#include <ecs/system_base.hpp>
#include <ecs/view.hpp>

#include <iostream>

namespace demo {

    struct Position{float x = 0.f; float y = 0.f;};
    struct Velocity{float x= 0.f; float y= 0.f;};


    class MovementSystem : public ecs::ISystem {
        public:
        void update(const ecs::SystemContext& context) override;
    };

    void MovementSystem::update(const ecs::SystemContext& context)
    {
        const float delta_seconds = context.delta_seconds;
        auto view = context.registry.view<Position,Velocity>();
        view.each([&](ecs::Entity, Position& position, Velocity& velocity) {
            position.x += velocity.x * delta_seconds;
            position.y += velocity.y * delta_seconds;
        });
    }
    
    class PrintSystem : public ecs::ISystem {
        public:
        void update(const ecs::SystemContext& context) override;
    };

    void PrintSystem::update(const ecs::SystemContext& context)
    {
        auto view = context.registry.view<Position>();
        // Entities print in reverse order (2, 1, 0): View::each iterates
        // backwards so that removing the current entity during iteration is safe.
        view.each([&](ecs::Entity entity,const Position& position) {
            std::cout << "Entity: " << entity.index << " ";
            std::cout << "Position: (" << position.x << ","<< position.y << ")\n";
        });
    }

}


int main() {
    ecs::Registry registry{}; 
    ecs::Scheduler scheduler{};

    scheduler.add_system<demo::MovementSystem>();
    scheduler.add_system<demo::PrintSystem>();


    auto entity1 = registry.create_entity();
    auto entity2 = registry.create_entity();
    auto entity3 = registry.create_entity();

    registry.add_component<demo::Position>(entity1, demo::Position{0.f, 0.f});
    registry.add_component<demo::Position>(entity2, demo::Position{0.f, 0.f});
    registry.add_component<demo::Position>(entity3, demo::Position{0.f, 0.f});
    
    registry.add_component<demo::Velocity>(entity1, demo::Velocity{1.f, 0.f});

    // 1 second per frame keeps the printed numbers easy to read; a real game
    // would pass the measured frame time, e.g. 1.0f / 60.0f at 60 FPS.
    constexpr float kDeltaSeconds = 1.f;
    constexpr int kFrameCount = 5;

    for (int frame = 1; frame <= kFrameCount; ++frame) {
        std::cout << "--- frame " << frame << " ---\n";
        scheduler.update(registry, kDeltaSeconds);
    }

} 