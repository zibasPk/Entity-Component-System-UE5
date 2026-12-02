#pragma once
#include <ecs/config.hpp>
#include <ecs/types.hpp>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <vector>

namespace ecs {

class ECS_API SparseSet {

public:
    // disables copy and move
    SparseSet(const SparseSet&) = delete;
    SparseSet& operator=(const SparseSet&) = delete;
    SparseSet(SparseSet&&) = delete;
    SparseSet& operator=(SparseSet&&) = delete;

    SparseSet();
    bool insert(Entity to_insert);
    bool erase(Entity to_erase) noexcept;
    std::size_t size() const noexcept;
    bool is_empty() const noexcept;
    bool is_valid_sparse(std::uint32_t index) const noexcept;

    /// @brief Finds where this exact entity (index and generation) is stored in the dense array.
    /// @return std::nullopt if the exact entity (index, generation) isn't in the dense set,
    /// otherwise the dense index
    std::optional<std::size_t> index_of(Entity entity) const noexcept;
    std::span<const Entity> entities() const noexcept;

private:
    static constexpr std::uint32_t kInvalidSparseEntry = std::numeric_limits<std::uint32_t>::max();
    std::vector<std::uint32_t> sparse_; // index to position in dense array
    std::vector<Entity> dense_;
};

} // namespace ecs
