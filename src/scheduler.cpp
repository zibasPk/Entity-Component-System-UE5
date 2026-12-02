#include <ecs/scheduler.hpp>
#include <ecs/registry.hpp>


void ecs::Scheduler::update(Registry &registry, float delta_seconds)
{
    const SystemContext context{registry, commands_, delta_seconds};

    for(size_t i = 0; i < systems_.size(); ++i) {
        systems_[i]->update(context);
        commands_.apply(registry);
    }
}
