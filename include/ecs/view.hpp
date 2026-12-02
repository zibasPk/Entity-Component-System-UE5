#pragma once
#include <ecs/component_pool.hpp>
#include <ecs/component_pool_base.hpp>
#include <ecs/types.hpp>

#include <algorithm>
#include <cstddef>
#include <span>
#include <tuple>

namespace ecs {
/// @brief A view captures the pools that exist when it is created. If a component type has never
/// been registered at that point, the view stays empty even after components of that type are
/// added. Create views right before using them.
template <typename... Ts>
class View {
    static_assert(sizeof...(Ts) > 0, "A view must name at least one component type.");

public:
    explicit View(ComponentPool<Ts>*... pools) noexcept : pools_{pools...} {}

    /// @brief Calls fn(entity, Ts&...) for every entity that has all of the view's components.
    /// Allowed directly inside fn:
    /// - creating entities, and adding or removing components of types not in this view;
    /// - removing this view's components from the current entity, or destroying it.
    /// Anything else that touches this view's types (destroying another entity, removing them
    /// from another entity, adding them to any entity) must be recorded in a CommandBuffer and
    /// applied after the loop. Done directly, an add can reallocate a pool and leave the
    /// references passed to fn dangling.
    template <typename Fn>
    void each(Fn&& fn) const;
    std::size_t size_hint() const noexcept;
    /// @return true if one of the view's pools is empty or doesn't exist, so each() visits
    /// nothing. false doesn't guarantee a visit: the pools may share no entity.
    bool empty() const noexcept;

private:
    /// @return the pool with the smallest entity list, or nullptr if one of the pools doesn't exist
    const IComponentPool* lead_pool() const noexcept;
    std::tuple<ComponentPool<Ts>*...> pools_;
};

template <typename... Ts>
inline std::size_t View<Ts...>::size_hint() const noexcept
{
    auto pool = lead_pool();
    if (pool == nullptr)
        return 0;
    return pool->entities().size();
}

template <typename... Ts>
inline bool View<Ts...>::empty() const noexcept
{
    auto pool = lead_pool();
    if (pool == nullptr)
        return true;
    return pool->entities().empty();
}

template <typename... Ts>
inline const IComponentPool* View<Ts...>::lead_pool() const noexcept
{
    return std::apply(
        [](ComponentPool<Ts>*... pools) -> const IComponentPool* {
            if ((... || (pools == nullptr)))
                return nullptr;

            return std::min({static_cast<const IComponentPool*>(pools)...},
                            [](const IComponentPool* lhs, const IComponentPool* rhs) noexcept {
                                return lhs->entities().size() < rhs->entities().size();
                            });
        },
        pools_);
}

template <typename... Ts>
template <typename Fn>
void View<Ts...>::each(Fn&& fn) const
{
    std::apply(
        [&](ComponentPool<Ts>*... pools) {
            const IComponentPool* smallest_pool = lead_pool();
            if (smallest_pool == nullptr)
                return;

            auto entities = smallest_pool->entities();
            for (std::size_t i = entities.size(); i > 0; --i) {
                entities = smallest_pool->entities();
                if (i > entities.size())
                    continue;
                const Entity entity = entities[i - 1];
                if (!(... && pools->contains(entity)))
                    continue;
                fn(entity, *pools->try_get(entity)...);
            }
        },
        pools_);
}
} // namespace ecs