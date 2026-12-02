#pragma once
#include <ecs/commands.hpp>
#include <ecs/types.hpp>
#include <ecs/registry.hpp>
#include <vector>
#include <memory>
#include <utility>
#include <cstddef>


namespace ecs{
    /// @brief Records changes to a Registry now and applies them later, at a point where no view is
    /// being iterated. This is the safe way to make the changes View::each forbids.
    /// - Deferred: destroy_entity, add_component, remove_component.
    /// - Not deferred: create_entity. Creating entities is allowed inside View::each, so create the
    ///   entity directly on the Registry and record its components here.
    /// - Nothing changes in the Registry until apply(). A component added through the buffer can't be
    ///   read back before then.
    /// - apply() runs commands in the order they were recorded.
    /// - A command that can't be applied does nothing, like the Registry call it wraps: adding to or
    ///   removing from a dead entity, adding a component the entity already has, destroying twice.
    ///   Stale handles are rejected by the generation check.
    /// - After apply() the buffer is empty and can be reused.
    class CommandBuffer {
    public:
        CommandBuffer() = default;
        CommandBuffer(const CommandBuffer&) = delete;
        CommandBuffer& operator=(const CommandBuffer&) = delete;
        CommandBuffer(CommandBuffer&&) noexcept = default;
        CommandBuffer& operator=(CommandBuffer&&) noexcept = default;

        void destroy_entity(Entity entity);
        template <typename T> void remove_component(Entity entity);
        /// @brief The component is built immediately from args, so arguments that refer to local
        /// variables are safe even though the add happens later.
        template <typename T, typename... Args> void add_component(Entity entity, Args&&... args);

        /// @brief Runs every recorded command on registry, in recorded order, then leaves the buffer empty.
        /// Commands recorded while applying go into the (empty) buffer for the next apply().
        /// If a command throws, the remaining commands are dropped.
        void apply(Registry& registry);
        bool empty() const noexcept;
        std::size_t size() const noexcept;

    private:
        std::vector<std::unique_ptr<detail::ICommand>> commands_;
    };

    template <typename T>
    inline void CommandBuffer::remove_component(Entity entity)
    {
        commands_.push_back(std::make_unique<detail::RemoveComponentCommand<T>>(entity));
    }

    template <typename T, typename... Args>
    inline void CommandBuffer::add_component(Entity entity, Args&&... args)
    {
        commands_.push_back(std::make_unique<detail::AddComponentCommand<T>>(entity, std::forward<Args>(args)...));
    }

}
