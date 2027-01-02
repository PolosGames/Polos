#include "polos/ecs/components/info_component.hpp"
#include "polos/ecs/components/transform_component.hpp"
#include "polos/ecs/components/visibility_component.hpp"
#include "polos/ecs/systems/mesh_instance_sync_system.hpp"
#include "polos/scene/scene.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <memory>

namespace polos::scene
{
namespace
{
TEST(SceneTest, CreatesAnActiveEditorCameraOutsideTheEntityHierarchy)
{
    auto       scene  = std::make_unique<polos::scene::scene>();
    auto const camera = scene->active_camera;

    ASSERT_TRUE(is_camera_valid(camera));
    EXPECT_EQ(scene->get_entity_pool_size(), 1U);
    EXPECT_TRUE(scene->get_child(scene->scene_root) == ecs::kInvalidEntityHandle);

    auto const* settings = scene->get_camera(camera);
    ASSERT_NE(settings, nullptr);
    EXPECT_EQ(settings->name, "Editor Camera"_sid);
    EXPECT_TRUE(settings->controller.enabled);
    EXPECT_EQ(settings->type, camera_type::kPerspective);
    EXPECT_GT(settings->near_z, 0.0F);
    EXPECT_GT(settings->far_z, settings->near_z);
    EXPECT_EQ(settings->position, (glm::vec3{0.0F, 0.0F, 5.0F}));
    EXPECT_EQ(settings->rotation, glm::vec3{0.0F});
}

TEST(SceneTest, ComponentRemovalAllowsReaddingWithoutAffectingOtherEntities)
{
    auto                            scene  = std::make_unique<polos::scene::scene>();
    auto const                      first  = scene->new_entity();
    auto const                      second = scene->new_entity();
    ecs::visibility_component const hidden{.is_visible = false};
    ecs::visibility_component const visible{.is_visible = true};
    auto*                           original = scene->add_component(first, hidden);
    ASSERT_NE(original, nullptr);
    ASSERT_NE(scene->add_component(second, visible), nullptr);

    EXPECT_EQ(scene->add_component(first, visible), nullptr);
    EXPECT_FALSE(original->is_visible);

    ASSERT_TRUE(scene->remove_component(first, ecs::component_type::kVisibility));

    EXPECT_FALSE(scene->has_component(first, ecs::component_type::kVisibility));
    EXPECT_EQ(scene->get_component<ecs::visibility_component>(first), nullptr);
    EXPECT_FALSE(scene->remove_component(first, ecs::component_type::kVisibility));
    EXPECT_TRUE(scene->get_component<ecs::visibility_component>(second)->is_visible);

    auto const* replacement = scene->add_component(first, visible);

    ASSERT_NE(replacement, nullptr);
    EXPECT_TRUE(replacement->is_visible);
    EXPECT_TRUE(scene->has_component(first, ecs::component_type::kVisibility));
}

TEST(SceneTest, RecycledSlotsRejectOldHandlesWithoutChangingTheNewEntity)
{
    auto       scene   = std::make_unique<polos::scene::scene>();
    auto const retired = scene->new_entity();
    ASSERT_NE(scene->add_component(retired, ecs::visibility_component{.is_visible = false}), nullptr);
    ASSERT_TRUE(scene->retire_entity(retired));
    auto const replacement = scene->new_entity();
    ASSERT_EQ(replacement.index, retired.index);
    ASSERT_NE(replacement.version, retired.version);

    EXPECT_FALSE(scene->has_component(replacement, ecs::component_type::kVisibility));
    EXPECT_EQ(scene->get_component<ecs::visibility_component>(retired), nullptr);
    EXPECT_EQ(scene->add_component(retired, ecs::visibility_component{}), nullptr);
    EXPECT_FALSE(scene->retire_entity(retired));
    EXPECT_FALSE(scene->remove_component(retired, ecs::component_type::kInfo));

    auto const* component = scene->add_component(replacement, ecs::visibility_component{});

    ASSERT_NE(component, nullptr);
    EXPECT_TRUE(component->is_visible);
    EXPECT_EQ(scene->get_entity_at_index(replacement.index).version, replacement.version);
}

TEST(SceneTest, RepeatedWritesShareOneDirtyEntryAndClearingAllowsNewWrites)
{
    auto       scene  = std::make_unique<polos::scene::scene>();
    auto const entity = scene->new_entity();
    ASSERT_NE(scene->add_component(entity, ecs::transform_component{}), nullptr);
    ASSERT_NE(scene->add_component(entity, ecs::visibility_component{}), nullptr);
    EXPECT_NE(scene->get_component<ecs::transform_component>(entity), nullptr);
    EXPECT_TRUE(scene->get_dirty_entities().empty());

    ASSERT_NE(scene->get_mutable_component<ecs::transform_component>(entity), nullptr);
    ASSERT_NE(scene->get_mutable_component<ecs::visibility_component>(entity), nullptr);
    ASSERT_NE(scene->get_mutable_component<ecs::transform_component>(entity), nullptr);

    auto dirty = scene->get_dirty_entities();
    ASSERT_EQ(dirty.size(), 1U);
    EXPECT_TRUE(dirty.front().handle == entity);
    EXPECT_EQ(dirty.front().component_mask.count(), 2U);
    EXPECT_TRUE(dirty.front().component_mask.test(static_cast<std::size_t>(ecs::component_type::kTransform)));
    EXPECT_TRUE(dirty.front().component_mask.test(static_cast<std::size_t>(ecs::component_type::kVisibility)));

    scene->clear_dirty_entities();
    EXPECT_TRUE(scene->get_dirty_entities().empty());

    ASSERT_NE(scene->get_mutable_component<ecs::visibility_component>(entity), nullptr);
    dirty = scene->get_dirty_entities();
    ASSERT_EQ(dirty.size(), 1U);
    EXPECT_EQ(dirty.front().component_mask.count(), 1U);
    EXPECT_TRUE(dirty.front().component_mask.test(static_cast<std::size_t>(ecs::component_type::kVisibility)));
}

TEST(SceneTest, RemovingDirtyEntriesKeepsLookupValidForSurvivorsAndRecycledSlots)
{
    auto       scene    = std::make_unique<polos::scene::scene>();
    auto const retired  = scene->new_entity();
    auto const survivor = scene->new_entity();
    for (auto entity : {retired, survivor})
    {
        ASSERT_NE(scene->add_component(entity, ecs::visibility_component{}), nullptr);
        ASSERT_NE(scene->get_mutable_component<ecs::visibility_component>(entity), nullptr);
    }

    ASSERT_TRUE(scene->retire_entity(retired));
    ASSERT_NE(scene->get_mutable_component<ecs::visibility_component>(survivor), nullptr);
    ASSERT_EQ(scene->get_dirty_entities().size(), 1U);
    EXPECT_TRUE(scene->get_dirty_entities().front().handle == survivor);

    auto const replacement = scene->new_entity();
    ASSERT_EQ(replacement.index, retired.index);
    ASSERT_NE(replacement.version, retired.version);
    ASSERT_NE(scene->add_component(replacement, ecs::visibility_component{}), nullptr);
    ASSERT_NE(scene->get_mutable_component<ecs::visibility_component>(replacement), nullptr);
    ASSERT_TRUE(scene->remove_component(survivor, ecs::component_type::kVisibility));
    ASSERT_EQ(scene->get_dirty_entities().size(), 1U);
    EXPECT_TRUE(scene->get_dirty_entities().front().handle == replacement);
}

TEST(SceneTest, MeshInstancesFollowComponentRemovalAndRecycledEntitySlots)
{
    auto                           scene = std::make_unique<polos::scene::scene>();
    ecs::mesh_instance_sync_system system;
    auto const                     parent = scene->new_entity();
    auto const                     child  = scene->new_entity(parent);

    ASSERT_NE(scene->add_component(child, ecs::transform_component{.position = {1.0F, 2.0F, 3.0F}}), nullptr);
    system.update(scene.get());
    auto&       render_data = scene->get_render_data();
    auto const& instances   = render_data.mesh_instances;
    auto const  first       = instances[child.index];
    EXPECT_EQ(first.parent_id, parent.index);
    EXPECT_EQ(first.position, (glm::vec3{1.0F, 2.0F, 3.0F}));

    auto* transform = scene->get_mutable_component<ecs::transform_component>(child);
    ASSERT_NE(transform, nullptr);
    transform->position.x = 4.0F;
    system.update(scene.get());
    scene->clear_dirty_entities();
    EXPECT_EQ(instances[child.index].position.x, 4.0F);
    auto& pending_uploads = render_data.pending_mesh_uploads;
    EXPECT_EQ(pending_uploads.count(child.index), 1U);
    pending_uploads.clear();

    ASSERT_TRUE(scene->remove_component(child, ecs::component_type::kTransform));
    system.update(scene.get());
    EXPECT_EQ(instances[child.index].position, glm::vec3{0.0F});
    EXPECT_EQ(instances[child.index].parent_id, parent.index);

    ASSERT_TRUE(scene->retire_entity(parent));
    auto const replacement = scene->new_entity();
    ASSERT_EQ(replacement.index, child.index);
    ASSERT_NE(replacement.version, child.version);
    ASSERT_NE(scene->add_component(replacement, ecs::transform_component{.position = {5.0F, 0.0F, 0.0F}}), nullptr);
    system.update(scene.get());
    EXPECT_EQ(instances[parent.index].parent_id, rendering::kRootParentId);
    EXPECT_EQ(instances[replacement.index].position.x, 5.0F);
    EXPECT_EQ(instances[replacement.index].parent_id, scene->scene_root.index);

    ASSERT_TRUE(scene->retire_entity(replacement));
    system.update(scene.get());
    EXPECT_EQ(instances[replacement.index].position, glm::vec3{0.0F});
    EXPECT_EQ(pending_uploads.count(replacement.index), 1U);
}

TEST(SceneTest, ActiveCameraSelectionAndCameraSlotRecycling)
{
    auto       scene  = std::make_unique<polos::scene::scene>();
    auto const camera = scene->create_camera(polos::scene::camera{.fov = 75.0F});
    ASSERT_TRUE(scene->set_active_camera(camera));
    EXPECT_TRUE(scene->active_camera == camera);

    EXPECT_FALSE(scene->set_active_camera(kInvalidCameraHandle));
    EXPECT_TRUE(scene->active_camera == camera);

    ASSERT_TRUE(scene->retire_camera(camera));
    EXPECT_TRUE(scene->active_camera == kInvalidCameraHandle);
    EXPECT_EQ(scene->get_camera(camera), nullptr);
    EXPECT_FALSE(scene->set_active_camera(camera));

    auto const replacement = scene->create_camera(polos::scene::camera{.fov = 90.0F});
    EXPECT_EQ(replacement.index, camera.index);
    EXPECT_NE(replacement.version, camera.version);
    EXPECT_FLOAT_EQ(scene->get_camera(replacement)->fov, 90.0F);
}

}// namespace
}// namespace polos::scene
