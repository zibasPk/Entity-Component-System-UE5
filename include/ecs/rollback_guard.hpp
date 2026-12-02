#pragma once
#include <type_traits>
#include <utility>

namespace ecs {
namespace detail {
/// @brief Runs a rollback function when the scope is left, unless commit() was called first.
/// Undoes a half-finished operation on any exit path, without a try/catch, so it also compiles
/// where exceptions are disabled.
template <typename Fn>
class RollbackGuard {
    static_assert(std::is_nothrow_invocable_v<Fn&>,
                  "The rollback runs in a destructor, so it must be noexcept.");
    static_assert(std::is_nothrow_move_constructible_v<Fn>,
                  "Creating the guard must not throw, or the rollback would be skipped.");

public:
    explicit RollbackGuard(Fn rollback) noexcept : rollback_(std::move(rollback)) {}

    // disables copy and move: a second guard would run the rollback twice
    RollbackGuard(const RollbackGuard&) = delete;
    RollbackGuard& operator=(const RollbackGuard&) = delete;
    RollbackGuard(RollbackGuard&&) = delete;
    RollbackGuard& operator=(RollbackGuard&&) = delete;

    ~RollbackGuard()
    {
        if (!committed_)
            rollback_();
    }

    /// @brief Marks the operation as successful: the rollback will not run.
    void commit() noexcept { committed_ = true; }

private:
    Fn rollback_;
    bool committed_ = false;
};
} // namespace detail
} // namespace ecs
