#include <ecs/scheduler.hpp>

#include <cstddef>

void ecs::Scheduler::update(Registry& registry, float delta_seconds)
{
    const SystemContext context{registry, commands_, delta_seconds};

    for (std::size_t i = 0; i < systems_.size(); ++i) {
        systems_[i]->update(context);
        commands_.apply(registry);
    }
}
