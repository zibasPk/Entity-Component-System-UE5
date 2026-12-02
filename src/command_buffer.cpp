#include <ecs/command_buffer.hpp>

namespace ecs {
    void CommandBuffer::destroy_entity(Entity entity)
    {
        commands_.push_back(std::make_unique<detail::DestroyEntityCommand>(entity));
    }

    void CommandBuffer::apply(Registry &registry)
    {
        if (empty()) return;
        std::vector<std::unique_ptr<detail::ICommand>> temp = std::move(commands_);
        commands_.clear(); // a moved-from vector is only "valid but unspecified"

        for (auto& command : temp)
        {
            command->apply(registry);
        }
    }

    bool CommandBuffer::empty() const noexcept
    {
        return commands_.empty();
    }

    std::size_t CommandBuffer::size() const noexcept
    {
        return commands_.size();
    }
}
