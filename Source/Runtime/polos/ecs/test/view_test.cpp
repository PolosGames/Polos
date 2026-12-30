#include "polos/ecs/components/camera_component.hpp"
#include "polos/ecs/components/mesh_renderer_component.hpp"
#include "polos/ecs/components/transform_component.hpp"
#include "polos/ecs/components/visibility_component.hpp"
#include "polos/ecs/view.hpp"

#include <gtest/gtest.h>

#include <memory>
#include <tuple>
#include <type_traits>
#include <vector>

namespace polos::ecs
{
namespace
{
auto expect_entity(entity_handle const t_actual, entity_handle const t_expected) -> void
{
    EXPECT_EQ(t_actual.index, t_expected.index);
    EXPECT_EQ(t_actual.version, t_expected.version);
}

TEST(ViewTest, FiltersByAllRequestedComponentsAndReturnsLiveComponentPointers)
{
    auto                       scene             = std::make_unique<scene::scene>();
    auto const                 camera_only       = scene->new_entity();
    auto const                 match             = scene->new_entity();
    auto const                 removed_component = scene->new_entity();
    auto const                 retired           = scene->new_entity();
    camera_component const     camera{.fov = 82.0F};
    visibility_component const hidden{.is_visible = false};
    ASSERT_NE(scene->add_component(camera_only, camera), nullptr);
    for (auto entity : {match, removed_component, retired})
    {
        SCOPED_TRACE(entity.index);
        ASSERT_NE(scene->add_component(entity, camera), nullptr);
        ASSERT_NE(scene->add_component(entity, hidden), nullptr);
    }
    ASSERT_TRUE(scene->remove_component(removed_component, component_type::kVisibility));
    ASSERT_TRUE(scene->retire_entity(retired));

    view<entity_handle, read<visibility_component>, write<camera_component>> const view{scene.get()};
    auto                                                                           iterator = view.begin();

    ASSERT_NE(iterator, view.end());
    auto [entity, visibility, actual_camera] = *iterator;
    static_assert(std::is_same_v<decltype(visibility), visibility_component const*>);
    static_assert(std::is_same_v<decltype(actual_camera), camera_component*>);
    expect_entity(entity, match);
    EXPECT_EQ(visibility, scene->get_component<visibility_component>(match));
    EXPECT_EQ(actual_camera, scene->get_component<camera_component>(match));
    EXPECT_FALSE(visibility->is_visible);
    EXPECT_FLOAT_EQ(actual_camera->fov, camera.fov);

    actual_camera->fov = 95.0F;
    ++iterator;

    EXPECT_EQ(iterator, view.end());
    EXPECT_FLOAT_EQ(scene->get_component<camera_component>(match)->fov, 95.0F);
}

TEST(ViewTest, GroupedAccessFlattensInDeclarationOrderAndRequiresEveryComponent)
{
    auto       scene              = std::make_unique<scene::scene>();
    auto const match              = scene->new_entity();
    auto const missing_visibility = scene->new_entity();
    for (auto entity : {match, missing_visibility})
    {
        ASSERT_NE(scene->add_component(entity, transform_component{}), nullptr);
        ASSERT_NE(scene->add_component(entity, mesh_renderer_component{}), nullptr);
    }
    ASSERT_NE(scene->add_component(match, visibility_component{}), nullptr);

    view<write<transform_component, mesh_renderer_component>, read<visibility_component>> const view{scene.get()};
    auto                                                                                        iterator = view.begin();
    ASSERT_NE(iterator, view.end());
    auto [transform, renderer, visibility] = *iterator;
    static_assert(std::is_same_v<decltype(transform), transform_component*>);
    static_assert(std::is_same_v<decltype(renderer), mesh_renderer_component*>);
    static_assert(std::is_same_v<decltype(visibility), visibility_component const*>);
    EXPECT_EQ(visibility, scene->get_component<visibility_component>(match));

    transform->position.x = 2.0F;
    renderer->mesh_id     = "mesh.test"_sid;
    EXPECT_FLOAT_EQ(scene->get_component<transform_component>(match)->position.x, 2.0F);
    EXPECT_EQ(scene->get_component<mesh_renderer_component>(match)->mesh_id, "mesh.test"_sid);
    EXPECT_EQ(++iterator, view.end());
}

TEST(ViewTest, UnfilteredViewSkipsRetiredSlotsAndExposesRecycledVersions)
{
    auto       scene    = std::make_unique<scene::scene>();
    auto const retired  = scene->new_entity();
    auto const survivor = scene->new_entity();
    ASSERT_TRUE(scene->retire_entity(retired));
    view<entity_handle> const view{scene.get()};

    std::vector<entity_handle> before_reuse;
    for (auto entity : view)
    {
        before_reuse.push_back(entity);
    }

    ASSERT_EQ(before_reuse.size(), 3U);
    expect_entity(before_reuse[0], scene->scene_root);
    expect_entity(before_reuse[1], scene->active_camera);
    expect_entity(before_reuse[2], survivor);

    auto const                 replacement = scene->new_entity();
    std::vector<entity_handle> after_reuse;
    for (auto entity : view)
    {
        after_reuse.push_back(entity);
    }

    ASSERT_EQ(after_reuse.size(), 4U);
    expect_entity(after_reuse[0], scene->scene_root);
    expect_entity(after_reuse[1], scene->active_camera);
    expect_entity(after_reuse[2], replacement);
    expect_entity(after_reuse[3], survivor);
    EXPECT_EQ(replacement.index, retired.index);
    EXPECT_NE(replacement.version, retired.version);
}

TEST(ViewTest, IteratorsSupportEmptyRangesCopiesAndPostIncrement)
{
    auto                                   scene = std::make_unique<scene::scene>();
    view<read<visibility_component>> const empty_view{scene.get()};

    EXPECT_EQ(empty_view.begin(), empty_view.end());
    EXPECT_EQ(empty_view.cbegin(), empty_view.cend());

    auto const   first  = scene->new_entity();
    auto const   second = scene->new_entity();
    view<> const view{scene.get()};
    auto         iterator         = view.cbegin();
    auto         independent_copy = iterator;

    auto previous = iterator++;

    expect_entity(*previous, scene->scene_root);
    expect_entity(*independent_copy, scene->scene_root);
    expect_entity(*iterator, scene->active_camera);

    ++iterator;

    expect_entity(*iterator, first);

    ++iterator;

    expect_entity(*iterator, second);

    ++iterator;

    EXPECT_EQ(iterator, view.cend());
}

}// namespace
}// namespace polos::ecs
