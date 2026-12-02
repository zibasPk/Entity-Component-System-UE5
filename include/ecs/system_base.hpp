#pragma once


namespace ecs{
    class Registry;
    class CommandBuffer;

    /// @brief Everything a system receives each update. New per-update data goes here as a new field,
    /// so adding it doesn't change the signature of every system.
    /// Passed as const&: the struct can't be changed, but registry and commands still refer to
    /// non-const objects, so systems can modify the world through them.
    struct SystemContext {
        Registry& registry;
        /// Applied by the Scheduler right after this system returns.
        CommandBuffer& commands;
        float delta_seconds;
    };

    class ISystem {
    public:
        // disables copy and move
        ISystem(const ISystem&) = delete;
        ISystem& operator=(const ISystem&) = delete;
        ISystem(ISystem&&) = delete;
        ISystem& operator=(ISystem&&) = delete;

        virtual ~ISystem() = default;
        virtual void update(const SystemContext& context) = 0;
    protected:
        ISystem() = default;
    };
}
