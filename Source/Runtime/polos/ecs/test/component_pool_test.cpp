#include "polos/ecs/component_pool.hpp"
#include "polos/ecs/components/visibility_component.hpp"

#include <gtest/gtest.h>

#include <cstddef>
#include <utility>

namespace polos::ecs
{
namespace
{
struct tracked_component
{
    static constexpr component_type kType = component_type::kVisibility;

    static inline std::size_t s_live_instances{0U};

    tracked_component()
    {
        ++s_live_instances;
    }

    ~tracked_component()
    {
        --s_live_instances;
    }
};

TEST(ComponentPoolTest, InitializesIndependentSlotsAndCanBeRecreated)
{
    component_pool pool;
    pool.create<visibility_component>();

    ASSERT_TRUE(pool.is_initialized());
    EXPECT_EQ(pool.elem_size, sizeof(visibility_component));
    EXPECT_TRUE(pool.get<visibility_component>(0U)->is_visible);
    EXPECT_TRUE(pool.get<visibility_component>(settings::kMaxEntities - 1U)->is_visible);

    pool.get<visibility_component>(0U)->is_visible = false;

    EXPECT_FALSE(pool.get<visibility_component>(0U)->is_visible);
    EXPECT_TRUE(pool.get<visibility_component>(1U)->is_visible);

    pool.destroy();
    pool.destroy();

    EXPECT_FALSE(pool.is_initialized());
    EXPECT_EQ(pool.elem_size, 0U);
    EXPECT_EQ(pool.get_total_components(), 0U);

    pool.create<visibility_component>();

    ASSERT_TRUE(pool.is_initialized());
    EXPECT_TRUE(pool.get<visibility_component>(0U)->is_visible);
}

TEST(ComponentPoolTest, MoveConstructionTransfersOwnershipAndPreservesAddresses)
{
    ASSERT_EQ(tracked_component::s_live_instances, 0U);

    {
        component_pool source;
        source.create<tracked_component>();
        auto const* original_slot = source.get<tracked_component>(17U);

        component_pool destination{std::move(source)};
        source.destroy();

        EXPECT_FALSE(source.is_initialized());
        ASSERT_TRUE(destination.is_initialized());
        EXPECT_EQ(destination.get<tracked_component>(17U), original_slot);
        EXPECT_EQ(tracked_component::s_live_instances, settings::kMaxEntities);
    }

    EXPECT_EQ(tracked_component::s_live_instances, 0U);
}

TEST(ComponentPoolTest, MoveAssignmentReleasesOldStorageAndTransfersOwnership)
{
    ASSERT_EQ(tracked_component::s_live_instances, 0U);

    {
        component_pool source;
        component_pool destination;
        source.create<tracked_component>();
        destination.create<tracked_component>();
        auto const* original_slot = source.get<tracked_component>(23U);
        ASSERT_EQ(tracked_component::s_live_instances, 2U * settings::kMaxEntities);

        destination = std::move(source);
        source.destroy();

        EXPECT_FALSE(source.is_initialized());
        ASSERT_TRUE(destination.is_initialized());
        EXPECT_EQ(destination.get<tracked_component>(23U), original_slot);
        EXPECT_EQ(tracked_component::s_live_instances, settings::kMaxEntities);
    }

    EXPECT_EQ(tracked_component::s_live_instances, 0U);
}

}// namespace
}// namespace polos::ecs
