#include <ecs/registry.hpp>
#include <ecs/scheduler.hpp>
#include <ecs/system_base.hpp>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

using ::testing::ElementsAre;

// Components live in a named namespace on purpose: component_type_id() hashes
// the type name, and every anonymous namespace prints the same way, so a
// Position declared in an anonymous namespace here would share its id with one
// declared the same way in another test file.
namespace scheduler_test {
struct Position {
    float x = 0.0f;
    float y = 0.0f;
};
} // namespace scheduler_test

namespace {

using scheduler_test::Position;

// ------------------------------------------------------------- test systems

// Appends its name to a shared log on every update, so tests can check the
// order systems ran in. The log is held by pointer, not reference, so the
// class stays assignable.
class LoggingSystem : public ecs::ISystem {
public:
    LoggingSystem(std::vector<std::string>& log, std::string name)
        : log_(&log), name_(std::move(name))
    {}

    void update(const ecs::SystemContext&) override { log_->push_back(name_); }

private:
    std::vector<std::string>* log_;
    std::string name_;
};

// Remembers everything it was called with.
class RecordingSystem : public ecs::ISystem {
public:
    void update(const ecs::SystemContext& context) override
    {
        ++update_count;
        last_registry = &context.registry;
        deltas.push_back(context.delta_seconds);
    }

    int update_count = 0;
    const ecs::Registry* last_registry = nullptr;
    std::vector<float> deltas;
};

// Creates one entity with a Position on every update.
class SpawnSystem : public ecs::ISystem {
public:
    void update(const ecs::SystemContext& context) override
    {
        const ecs::Entity entity = context.registry.create_entity();
        EXPECT_NE(context.registry.add_component<Position>(entity), nullptr);
    }
};

// Records how many entities have a Position each time it runs.
class PositionCounter : public ecs::ISystem {
public:
    void update(const ecs::SystemContext& context) override
    {
        counts.push_back(context.registry.view<Position>().size_hint());
    }

    std::vector<std::size_t> counts;
};

// From inside each(), records a destroy for every entity with a Position.
// Also remembers how many were still alive right after recording.
class DestroyAllPositions : public ecs::ISystem {
public:
    void update(const ecs::SystemContext& context) override
    {
        context.registry.view<Position>().each(
            [&](ecs::Entity entity, Position&) { context.commands.destroy_entity(entity); });
        alive_after_recording = context.registry.view<Position>().size_hint();
    }

    std::size_t alive_after_recording = 0;
};

// Records whether the command buffer was empty when this system started.
class BufferProbe : public ecs::ISystem {
public:
    void update(const ecs::SystemContext& context) override
    {
        buffer_was_empty.push_back(context.commands.empty());
    }

    std::vector<bool> buffer_was_empty;
};

// Has the right update() signature but does NOT derive from ISystem.
struct LooksLikeASystem {
    void update(const ecs::SystemContext&) {}
};

// ---------------------------------------------------- compile-time contract

// True when scheduler.add_system<T>() is a valid expression. The expression is
// never executed: the compiler only checks whether it would compile.
template <typename T>
concept AddableSystem = requires(ecs::Scheduler& scheduler) { scheduler.add_system<T>(); };

static_assert(AddableSystem<RecordingSystem>,
              "A default-constructible ISystem subclass must be accepted.");
static_assert(!AddableSystem<int>, "Non-class types must be rejected.");
static_assert(!AddableSystem<Position>, "Components are not systems.");
static_assert(!AddableSystem<LooksLikeASystem>,
              "Having an update() is not enough; the type must derive from ISystem.");

// Registry is neither copyable nor movable, so it lives as a fixture member;
// every TEST_F gets a fresh registry and scheduler.
class SchedulerTest : public ::testing::Test {
protected:
    void spawn_positions(int count)
    {
        for (int i = 0; i < count; ++i) {
            const ecs::Entity entity = registry_.create_entity();
            ASSERT_NE(registry_.add_component<Position>(entity), nullptr);
        }
    }

    ecs::Registry registry_;
    ecs::Scheduler scheduler_;
};

} // namespace

// ----------------------------------------------------------------- add_system

TEST_F(SchedulerTest, AddSystemReturnsTheStoredSystem)
{
    RecordingSystem& system = scheduler_.add_system<RecordingSystem>();

    EXPECT_EQ(system.update_count, 0) << "add_system must not run the system";

    scheduler_.update(registry_, 0.016f);

    EXPECT_EQ(system.update_count, 1);
}

TEST_F(SchedulerTest, AddSystemForwardsConstructorArguments)
{
    std::vector<std::string> log;
    scheduler_.add_system<LoggingSystem>(log, "movement");

    scheduler_.update(registry_, 0.016f);

    EXPECT_THAT(log, ElementsAre("movement"));
}

// Systems are stored behind unique_ptr, so growing the vector moves the
// pointers, not the systems themselves.
TEST_F(SchedulerTest, ReturnedReferenceStaysValidAfterAddingMoreSystems)
{
    RecordingSystem& first = scheduler_.add_system<RecordingSystem>();
    for (int i = 0; i < 100; ++i)
        scheduler_.add_system<RecordingSystem>();

    scheduler_.update(registry_, 0.016f);

    EXPECT_EQ(first.update_count, 1);
}

// --------------------------------------------------------------------- order

TEST_F(SchedulerTest, RunsSystemsInInsertionOrder)
{
    std::vector<std::string> log;
    scheduler_.add_system<LoggingSystem>(log, "input");
    scheduler_.add_system<LoggingSystem>(log, "movement");
    scheduler_.add_system<LoggingSystem>(log, "collision");

    scheduler_.update(registry_, 0.016f);
    scheduler_.update(registry_, 0.016f);

    EXPECT_THAT(log,
                ElementsAre("input", "movement", "collision", "input", "movement", "collision"));
}

TEST_F(SchedulerTest, SystemAddedBetweenUpdatesRunsAfterExistingOnes)
{
    std::vector<std::string> log;
    scheduler_.add_system<LoggingSystem>(log, "first");
    scheduler_.update(registry_, 0.016f);

    scheduler_.add_system<LoggingSystem>(log, "second");
    scheduler_.update(registry_, 0.016f);

    EXPECT_THAT(log, ElementsAre("first", "first", "second"));
}

TEST_F(SchedulerTest, EachUpdateRunsEverySystemExactlyOnce)
{
    RecordingSystem& a = scheduler_.add_system<RecordingSystem>();
    RecordingSystem& b = scheduler_.add_system<RecordingSystem>();

    for (int i = 0; i < 3; ++i)
        scheduler_.update(registry_, 0.016f);

    EXPECT_EQ(a.update_count, 3);
    EXPECT_EQ(b.update_count, 3);
}

// ---------------------------------------------------------------- arguments

// Exact float equality is intended: the scheduler must pass the value through
// untouched, not scale or clamp it.
TEST_F(SchedulerTest, ForwardsDeltaSecondsUnchanged)
{
    RecordingSystem& system = scheduler_.add_system<RecordingSystem>();

    scheduler_.update(registry_, 0.016f);
    scheduler_.update(registry_, 0.5f);
    scheduler_.update(registry_, 0.0f);

    EXPECT_THAT(system.deltas, ElementsAre(0.016f, 0.5f, 0.0f));
}

TEST_F(SchedulerTest, PassesTheGivenRegistryToEverySystem)
{
    RecordingSystem& a = scheduler_.add_system<RecordingSystem>();
    RecordingSystem& b = scheduler_.add_system<RecordingSystem>();

    scheduler_.update(registry_, 0.016f);

    EXPECT_EQ(a.last_registry, &registry_);
    EXPECT_EQ(b.last_registry, &registry_);
}

// The scheduler is not bound to one registry: it uses whichever it is given.
TEST_F(SchedulerTest, UsesWhicheverRegistryIsPassedToUpdate)
{
    RecordingSystem& system = scheduler_.add_system<RecordingSystem>();
    ecs::Registry other;

    scheduler_.update(other, 0.016f);

    EXPECT_EQ(system.last_registry, &other);
}

// ------------------------------------------------------- shared registry state

TEST_F(SchedulerTest, LaterSystemsSeeChangesFromEarlierSystemsInTheSameUpdate)
{
    scheduler_.add_system<SpawnSystem>();
    PositionCounter& counter = scheduler_.add_system<PositionCounter>();

    scheduler_.update(registry_, 0.016f);
    scheduler_.update(registry_, 0.016f);

    EXPECT_THAT(counter.counts, ElementsAre(1u, 2u));
}

TEST_F(SchedulerTest, EarlierSystemsSeeChangesFromLaterSystemsOnTheNextUpdate)
{
    PositionCounter& counter = scheduler_.add_system<PositionCounter>();
    scheduler_.add_system<SpawnSystem>();

    scheduler_.update(registry_, 0.016f);
    scheduler_.update(registry_, 0.016f);

    EXPECT_THAT(counter.counts, ElementsAre(0u, 1u));
}

// ------------------------------------------------------------ command buffer

TEST_F(SchedulerTest, CommandsAreNotVisibleInsideTheSystemThatRecordedThem)
{
    spawn_positions(3);
    DestroyAllPositions& destroyer = scheduler_.add_system<DestroyAllPositions>();

    scheduler_.update(registry_, 0.016f);

    EXPECT_EQ(destroyer.alive_after_recording, 3u);
}

TEST_F(SchedulerTest, CommandsAreAppliedBeforeTheNextSystemRuns)
{
    spawn_positions(3);
    scheduler_.add_system<DestroyAllPositions>();
    PositionCounter& counter = scheduler_.add_system<PositionCounter>();

    scheduler_.update(registry_, 0.016f);

    EXPECT_THAT(counter.counts, ElementsAre(0u));
}

TEST_F(SchedulerTest, CommandsFromTheLastSystemAreAppliedBeforeUpdateReturns)
{
    spawn_positions(3);
    scheduler_.add_system<DestroyAllPositions>();

    scheduler_.update(registry_, 0.016f);

    EXPECT_TRUE(registry_.view<Position>().empty());
}

TEST_F(SchedulerTest, EverySystemStartsWithAnEmptyCommandBuffer)
{
    spawn_positions(3);
    scheduler_.add_system<DestroyAllPositions>();
    BufferProbe& probe = scheduler_.add_system<BufferProbe>();

    scheduler_.update(registry_, 0.016f);
    scheduler_.update(registry_, 0.016f);

    EXPECT_THAT(probe.buffer_was_empty, ElementsAre(true, true));
}
