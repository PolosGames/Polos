#include "polos/ecs/components/camera_component.hpp"
#include "polos/ecs/components/info_component.hpp"
#include "polos/scene/scene.hpp"

#include <gtest/gtest.h>

#include <memory>
#include <random>
#include <vector>

namespace polos::scene
{
namespace
{
auto expect_entity(ecs::entity_handle const t_actual, ecs::entity_handle const t_expected) -> void
{
    EXPECT_EQ(t_actual.index, t_expected.index);
    EXPECT_EQ(t_actual.version, t_expected.version);
}

TEST(SceneGraph, LinksAndMiddleSiblingRemoval)
{
    scene_graph              graph;
    ecs::entity_handle const a{1U, 3U};
    ecs::entity_handle const b{2U, 4U};
    ecs::entity_handle const c{3U, 5U};
    auto const               handle_a = graph.add_child(0U, a);
    auto const               handle_b = graph.add_child(0U, b);
    auto const               handle_c = graph.add_child(0U, c);
    expect_entity(graph.get_child(0U), c);
    expect_entity(graph.get_next_sibling(handle_c), b);
    expect_entity(graph.get_next_sibling(handle_b), a);
    expect_entity(graph.get_parent(handle_a), (ecs::entity_handle{0U, 0U}));

    EXPECT_EQ(graph.retire_node(handle_b), 1U);

    expect_entity(graph.get_next_sibling(handle_c), a);

    EXPECT_EQ(graph.retire_node(handle_c), 1U);

    expect_entity(graph.get_child(0U), a);

    EXPECT_EQ(graph.retire_node(handle_a), 1U);

    expect_entity(graph.get_child(0U), ecs::kInvalidEntityHandle);
}

TEST(SceneGraph, SubtreeRemovalAndStaleHandles)
{
    scene_graph graph;
    auto const  a = graph.add_child(0U, {1U, 0U});
    auto const  b = graph.add_child(a, {2U, 0U});

    ASSERT_NE(graph.add_child(b, {3U, 0U}), kInvalidSceneGraphHandle);

    auto const sibling = graph.add_child(0U, {4U, 0U});

    EXPECT_EQ(graph.retire_node(a), 3U);

    auto const reused = graph.add_child(0U, {5U, 7U});

    EXPECT_NE(reused, a);
    EXPECT_EQ(graph.retire_node(a), 0U);
    EXPECT_EQ(graph.add_child(a, {6U, 0U}), kInvalidSceneGraphHandle);

    expect_entity(graph.get_parent(a), ecs::kInvalidEntityHandle);
    expect_entity(graph.get_child(b), ecs::kInvalidEntityHandle);
    expect_entity(graph.get_parent(sibling), (ecs::entity_handle{0U, 0U}));

    EXPECT_TRUE(graph.retire_child(0U));

    expect_entity(graph.get_child(0U), (ecs::entity_handle{4U, 0U}));

    EXPECT_EQ(graph.retire_all_children(0U), 1U);
    EXPECT_FALSE(graph.retire_child(0U));
    EXPECT_EQ(graph.retire_node(0U), 0U);
    EXPECT_EQ(graph.retire_all_children(kInvalidSceneGraphHandle), 0U);
    EXPECT_EQ(graph.add_child(0U, ecs::kInvalidEntityHandle), kInvalidSceneGraphHandle);

    expect_entity(graph.get_next_sibling(kInvalidSceneGraphHandle), ecs::kInvalidEntityHandle);
}

TEST(SceneGraph, FullCapacityDeepTreeAndReuse)
{
    scene_graph        graph;
    scene_graph_handle parent = 0U;
    for (ecs::entity_index i = 1U; i < ecs::settings::kMaxEntities; ++i)
    {
        parent = graph.add_child(parent, {i, 0U});
        ASSERT_NE(parent, kInvalidSceneGraphHandle);
    }

    EXPECT_EQ(graph.add_child(0U, {1U, 0U}), kInvalidSceneGraphHandle);
    EXPECT_EQ(graph.retire_all_children(0U), ecs::settings::kMaxEntities - 1U);
    EXPECT_EQ(graph.retire_all_children(0U), 0U);
    EXPECT_NE(graph.add_child(0U, {1U, 1U}), kInvalidSceneGraphHandle);
}

TEST(SceneGraph, RandomTreeMatchesParentModel)
{
    scene_graph                     graph;
    std::mt19937                    random{42U};
    constexpr ecs::entity_index     kCount = 4096U;
    std::vector<scene_graph_handle> handles{0U};
    std::vector<ecs::entity_index>  parents{0U};
    std::vector<bool>               alive(kCount, true);
    for (ecs::entity_index i = 1U; i < kCount; ++i)
    {
        auto const parent = random() % i;
        parents.push_back(parent);
        handles.push_back(graph.add_child(handles[parent], {i, 0U}));
    }

    for (ecs::entity_index iteration = 0U; iteration < 256U; ++iteration)
    {
        SCOPED_TRACE(iteration);

        auto const    root     = 1U + random() % (kCount - 1U);
        std::uint32_t expected = 0U;
        if (alive[root])
        {
            for (ecs::entity_index i = root; i < kCount; ++i)
            {
                auto ancestor = i;
                while (ancestor > root)
                {
                    ancestor = parents[ancestor];
                }
                if (ancestor == root && alive[i])
                {
                    alive[i] = false;
                    ++expected;
                }
            }
        }
        ASSERT_EQ(graph.retire_node(handles[root]), expected);
    }

    for (ecs::entity_index parent = 0U; parent < kCount; ++parent)
    {
        SCOPED_TRACE(parent);

        if (!alive[parent])
        {
            continue;
        }
        auto child = graph.get_child(handles[parent]);
        for (ecs::entity_index i = kCount - 1U; i > parent; --i)
        {
            if (alive[i] && parents[i] == parent)
            {
                expect_entity(child, (ecs::entity_handle{i, 0U}));
                child = graph.get_next_sibling(handles[i]);
            }
        }
        expect_entity(child, ecs::kInvalidEntityHandle);
    }
}

TEST(SceneHierarchy, RetiresDescendantsAndReusesEntities)
{
    auto       scene   = std::make_unique<polos::scene::scene>();
    auto const a       = scene->new_entity();
    auto const b       = scene->new_entity(a);
    auto const c       = scene->new_entity(b);
    auto const sibling = scene->new_entity();
    expect_entity(scene->get_parent(a), scene->scene_root);
    expect_entity(scene->get_child(a), b);
    expect_entity(scene->get_next_sibling(sibling), a);

    EXPECT_FALSE(scene->remove_component(a, ecs::component_type::kInfo));
    ASSERT_NE(scene->add_component(c, ecs::camera_component{}), nullptr);
    ASSERT_TRUE(scene->set_active_camera(c));
    EXPECT_TRUE(scene->retire_entity(a));

    expect_entity(scene->active_camera, ecs::kInvalidEntityHandle);
    expect_entity(scene->get_child(scene->scene_root), sibling);
    for (auto const handle : {a, b, c})
    {
        SCOPED_TRACE(handle.index);

        auto const* data = scene->get_entity_data_by_index(handle.index);
        ASSERT_NE(data, nullptr);
        EXPECT_EQ(data->handle.index, ecs::kInvalidEntityIndex);
        EXPECT_TRUE(data->component_mask.none());
        expect_entity(scene->get_parent(handle), ecs::kInvalidEntityHandle);
    }

    auto const reused = scene->new_entity();

    EXPECT_EQ(reused.index, c.index);
    EXPECT_NE(reused.version, c.version);

    expect_entity(scene->get_parent(reused), scene->scene_root);

    EXPECT_FALSE(scene->retire_entity(scene->scene_root));

    expect_entity(scene->get_parent(scene->scene_root), ecs::kInvalidEntityHandle);
}
}// namespace
}// namespace polos::scene
