#include <ecs/command_buffer.hpp>
#include <ecs/registry.hpp>
#include <ecs/types.hpp>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <memory>
#include <vector>

using ::testing::UnorderedElementsAre;

// Named namespace, not anonymous: component_type_id() hashes the type name,
// and every anonymous namespace prints the same way (see scheduler_test.cpp).
namespace command_buffer_test {
struct Position {
    float x = 0.0f;
    float y = 0.0f;
};
struct Health {
    int value = 0;
};
struct MoveOnly {
    std::unique_ptr<int> value;
};
} // namespace command_buffer_test

namespace {

using command_buffer_test::Health;
using command_buffer_test::MoveOnly;
using command_buffer_test::Position;

// Registry is neither copyable nor movable, so it lives as a fixture member;
// every TEST_F gets a fresh registry and buffer.
class CommandBufferTest : public ::testing::Test {
protected:
    ecs::Registry registry_;
    ecs::CommandBuffer buffer_;
};

} // namespace

// ------------------------------------------------------------------ recording

TEST_F(CommandBufferTest, NewBufferIsEmpty)
{
    EXPECT_TRUE(buffer_.empty());
    EXPECT_EQ(buffer_.size(), 0u);
}

TEST_F(CommandBufferTest, RecordingDoesNotChangeTheRegistry)
{
    const ecs::Entity entity = registry_.create_entity();
    ASSERT_NE(registry_.add_component<Position>(entity), nullptr);

    buffer_.add_component<Health>(entity, 10);
    buffer_.remove_component<Position>(entity);
    buffer_.destroy_entity(entity);

    EXPECT_EQ(buffer_.size(), 3u);
    EXPECT_FALSE(buffer_.empty());
    EXPECT_TRUE(registry_.is_alive(entity));
    EXPECT_TRUE(registry_.has_component<Position>(entity));
    EXPECT_FALSE(registry_.has_component<Health>(entity));
}

// -------------------------------------------------------------- each command

TEST_F(CommandBufferTest, ApplyAddsComponentBuiltFromArguments)
{
    const ecs::Entity entity = registry_.create_entity();

    buffer_.add_component<Position>(entity, 1.0f, 2.0f);
    buffer_.apply(registry_);

    const Position* position = registry_.get_component<Position>(entity);
    ASSERT_NE(position, nullptr);
    EXPECT_EQ(position->x, 1.0f);
    EXPECT_EQ(position->y, 2.0f);
}

TEST_F(CommandBufferTest, ApplyAddsDefaultConstructedComponentWithoutArguments)
{
    const ecs::Entity entity = registry_.create_entity();

    buffer_.add_component<Health>(entity);
    buffer_.apply(registry_);

    const Health* health = registry_.get_component<Health>(entity);
    ASSERT_NE(health, nullptr);
    EXPECT_EQ(health->value, 0);
}

TEST_F(CommandBufferTest, ApplyRemovesComponent)
{
    const ecs::Entity entity = registry_.create_entity();
    ASSERT_NE(registry_.add_component<Position>(entity), nullptr);

    buffer_.remove_component<Position>(entity);
    buffer_.apply(registry_);

    EXPECT_TRUE(registry_.is_alive(entity));
    EXPECT_FALSE(registry_.has_component<Position>(entity));
}

TEST_F(CommandBufferTest, ApplyDestroysEntity)
{
    const ecs::Entity entity = registry_.create_entity();
    ASSERT_NE(registry_.add_component<Position>(entity), nullptr);

    buffer_.destroy_entity(entity);
    buffer_.apply(registry_);

    EXPECT_FALSE(registry_.is_alive(entity));
    EXPECT_TRUE(registry_.view<Position>().empty());
}

TEST_F(CommandBufferTest, MoveOnlyComponentIsMovedIntoTheRegistry)
{
    const ecs::Entity entity = registry_.create_entity();

    buffer_.add_component<MoveOnly>(entity, std::make_unique<int>(7));
    buffer_.apply(registry_);

    const MoveOnly* component = registry_.get_component<MoveOnly>(entity);
    ASSERT_NE(component, nullptr);
    ASSERT_NE(component->value, nullptr);
    EXPECT_EQ(*component->value, 7);
}

// The component is built when recorded, so changing the argument afterwards
// (or letting it go out of scope) doesn't affect what gets added.
TEST_F(CommandBufferTest, AddComponentCopiesArgumentsWhenRecorded)
{
    const ecs::Entity entity = registry_.create_entity();
    Health health{5};

    buffer_.add_component<Health>(entity, health);
    health.value = 99;
    buffer_.apply(registry_);

    const Health* stored = registry_.get_component<Health>(entity);
    ASSERT_NE(stored, nullptr);
    EXPECT_EQ(stored->value, 5);
}

// ---------------------------------------------------------------------- apply

TEST_F(CommandBufferTest, ApplyOnEmptyBufferDoesNothing)
{
    const ecs::Entity entity = registry_.create_entity();

    buffer_.apply(registry_);

    EXPECT_TRUE(registry_.is_alive(entity));
    EXPECT_TRUE(buffer_.empty());
}

TEST_F(CommandBufferTest, ApplyEmptiesTheBuffer)
{
    const ecs::Entity entity = registry_.create_entity();
    buffer_.add_component<Health>(entity, 1);
    buffer_.destroy_entity(entity);

    buffer_.apply(registry_);

    EXPECT_TRUE(buffer_.empty());
    EXPECT_EQ(buffer_.size(), 0u);
}

TEST_F(CommandBufferTest, BufferCanBeReusedAfterApply)
{
    const ecs::Entity first = registry_.create_entity();
    const ecs::Entity second = registry_.create_entity();

    buffer_.destroy_entity(first);
    buffer_.apply(registry_);
    buffer_.destroy_entity(second);
    buffer_.apply(registry_);

    EXPECT_FALSE(registry_.is_alive(first));
    EXPECT_FALSE(registry_.is_alive(second));
    EXPECT_TRUE(buffer_.empty());
}

// ---------------------------------------------------------------------- order

TEST_F(CommandBufferTest, AddThenRemoveLeavesNoComponent)
{
    const ecs::Entity entity = registry_.create_entity();

    buffer_.add_component<Health>(entity, 1);
    buffer_.remove_component<Health>(entity);
    buffer_.apply(registry_);

    EXPECT_FALSE(registry_.has_component<Health>(entity));
}

TEST_F(CommandBufferTest, RemoveThenAddReplacesTheComponent)
{
    const ecs::Entity entity = registry_.create_entity();
    ASSERT_NE(registry_.add_component<Health>(entity, 1), nullptr);

    buffer_.remove_component<Health>(entity);
    buffer_.add_component<Health>(entity, 2);
    buffer_.apply(registry_);

    const Health* health = registry_.get_component<Health>(entity);
    ASSERT_NE(health, nullptr);
    EXPECT_EQ(health->value, 2);
}

TEST_F(CommandBufferTest, AddThenDestroyLeavesEntityDead)
{
    const ecs::Entity entity = registry_.create_entity();

    buffer_.add_component<Health>(entity, 1);
    buffer_.destroy_entity(entity);
    buffer_.apply(registry_);

    EXPECT_FALSE(registry_.is_alive(entity));
    EXPECT_TRUE(registry_.view<Health>().empty());
}

// --------------------------------------------------------- silent no-ops

TEST_F(CommandBufferTest, AddAfterDestroyIsANoOp)
{
    const ecs::Entity entity = registry_.create_entity();

    buffer_.destroy_entity(entity);
    buffer_.add_component<Health>(entity, 1);
    buffer_.apply(registry_);

    EXPECT_FALSE(registry_.is_alive(entity));
    EXPECT_TRUE(registry_.view<Health>().empty());
}

TEST_F(CommandBufferTest, AddingAnExistingComponentKeepsTheOriginal)
{
    const ecs::Entity entity = registry_.create_entity();
    ASSERT_NE(registry_.add_component<Health>(entity, 1), nullptr);

    buffer_.add_component<Health>(entity, 2);
    buffer_.apply(registry_);

    const Health* health = registry_.get_component<Health>(entity);
    ASSERT_NE(health, nullptr);
    EXPECT_EQ(health->value, 1);
}

TEST_F(CommandBufferTest, DestroyingTwiceIsANoOp)
{
    const ecs::Entity entity = registry_.create_entity();

    buffer_.destroy_entity(entity);
    buffer_.destroy_entity(entity);
    buffer_.apply(registry_);

    EXPECT_FALSE(registry_.is_alive(entity));
}

// The old handle's index gets reused by a new entity before apply runs. The
// generation check must stop the command from touching the new entity.
TEST_F(CommandBufferTest, CommandsForStaleHandlesDoNotAffectReusedIndex)
{
    const ecs::Entity old_entity = registry_.create_entity();
    buffer_.add_component<Health>(old_entity, 1);
    buffer_.destroy_entity(old_entity);

    ASSERT_TRUE(registry_.destroy_entity(old_entity));
    const ecs::Entity new_entity = registry_.create_entity();
    ASSERT_EQ(new_entity.index, old_entity.index) << "test needs the index to be reused";

    buffer_.apply(registry_);

    EXPECT_TRUE(registry_.is_alive(new_entity));
    EXPECT_FALSE(registry_.has_component<Health>(new_entity));
}

// --------------------------------------------- structural changes during each

// The case the buffer exists for: inside each(), destroying a *different*
// entity and adding a viewed component to new entities. Done directly, both
// break the View::each rules; recorded, they are applied after the loop.
TEST_F(CommandBufferTest, StructuralChangesRecordedDuringEachAreAppliedAfterwards)
{
    const ecs::Entity a = registry_.create_entity();
    const ecs::Entity b = registry_.create_entity();
    const ecs::Entity c = registry_.create_entity();
    const ecs::Entity d = registry_.create_entity();
    for (const ecs::Entity entity : {a, b, c, d})
        ASSERT_NE(registry_.add_component<Position>(entity), nullptr);

    std::vector<ecs::Entity> visited;
    registry_.view<Position>().each([&](ecs::Entity entity, Position&) {
        visited.push_back(entity);
        if (entity == d)
            buffer_.destroy_entity(a);

        // Creating entities directly is allowed; their components go through the buffer.
        const ecs::Entity spawned = registry_.create_entity();
        buffer_.add_component<Position>(spawned);
    });

    // Every original entity is still visited, including a; nothing spawned is.
    EXPECT_THAT(visited, UnorderedElementsAre(a, b, c, d));

    buffer_.apply(registry_);

    EXPECT_FALSE(registry_.is_alive(a));
    EXPECT_EQ(registry_.view<Position>().size_hint(), 3u + 4u);
}
