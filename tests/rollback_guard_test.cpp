#include <ecs/rollback_guard.hpp>

#include <gtest/gtest.h>

#include <stdexcept>
#include <type_traits>

namespace {
struct Rollback {
    void operator()() noexcept {}
};
using Guard = ecs::detail::RollbackGuard<Rollback>;

static_assert(!std::is_copy_constructible_v<Guard>);
static_assert(!std::is_copy_assignable_v<Guard>);
static_assert(!std::is_move_constructible_v<Guard>);
static_assert(!std::is_move_assignable_v<Guard>);
} // namespace

TEST(RollbackGuardTest, RunsTheRollbackOnceAtScopeExit)
{
    int calls = 0;
    {
        ecs::detail::RollbackGuard guard([&]() noexcept { ++calls; });
        EXPECT_EQ(calls, 0);
    }
    EXPECT_EQ(calls, 1);
}

TEST(RollbackGuardTest, CommitCancelsTheRollback)
{
    int calls = 0;
    {
        ecs::detail::RollbackGuard guard([&]() noexcept { ++calls; });
        guard.commit();
    }
    EXPECT_EQ(calls, 0);
}

TEST(RollbackGuardTest, RunsTheRollbackWhenAnExceptionLeavesTheScope)
{
    int calls = 0;
    try {
        ecs::detail::RollbackGuard guard([&]() noexcept { ++calls; });
        throw std::runtime_error("failure before commit");
    } catch (const std::runtime_error&) {
        EXPECT_EQ(calls, 1);
    }
    EXPECT_EQ(calls, 1);
}
