#pragma once
#include <vector>
#include <memory>
#include <ecs/system_base.hpp>
#include <ecs/command_buffer.hpp>
#include <concepts>
#include <utility>

namespace ecs {

    class Registry;

    class Scheduler {
    public:
        Scheduler() = default;
        Scheduler(const Scheduler&) = delete;
        Scheduler& operator=(const Scheduler&) = delete;
        Scheduler(Scheduler&&) noexcept = default;
        Scheduler& operator=(Scheduler&&) noexcept = default;

        template <typename T, typename... Args>
            requires std::derived_from<T, ISystem>
        T& add_system(Args&&... args);

        /// @brief Runs every system in insertion order. After each system, the commands it recorded
        /// are applied, so the next system sees a consistent world. The buffer is empty when this returns.
        void update(Registry& registry, float delta_seconds);

    private:
        std::vector<std::unique_ptr<ISystem>> systems_;
        CommandBuffer commands_;
    };

    template <typename T, typename... Args>
            requires std::derived_from<T, ISystem>
    inline T &Scheduler::add_system(Args &&...args)
    {
        auto system = std::make_unique<T>(std::forward<Args>(args)...);
        T& ref = *system;

        systems_.push_back(std::move(system));

        return ref;
    }

}
