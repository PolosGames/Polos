#include "polos/ecs/components/camera_component.hpp"
#include "polos/ecs/components/editor_camera_controller_component.hpp"
#include "polos/ecs/components/info_component.hpp"
#include "polos/ecs/components/light_component.hpp"
#include "polos/ecs/components/mesh_renderer_component.hpp"
#include "polos/ecs/components/transform_component.hpp"
#include "polos/ecs/components/visibility_component.hpp"
#include "polos/ecs/view.hpp"
#include "polos/scene/scene.hpp"
#include "polos/scene/scene_error_domain.hpp"
#include "polos/scene/scene_manager.hpp"
#include "polos/utils/string_map.hpp"
#include "polos/utils/yaml_read.hpp"

#include <gtest/gtest.h>

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <future>
#include <initializer_list>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace polos::scene
{
class scene_serialization_test : public ::testing::Test
{
protected:
    void SetUp() override
    {
        m_manager                 = std::make_unique<scene_manager>();
        scene_manager::s_instance = m_manager.get();

        m_scene = m_manager->create_scene("SerializationTest", true);
        // These fixtures build their own camera and hierarchy, including root-only scenes.
        ASSERT_TRUE(m_scene->retire_entity(m_scene->active_camera));

        m_directory = std::filesystem::temp_directory_path() / ("polos-save-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        std::filesystem::create_directory(m_directory);
    }

    void TearDown() override
    {
        scene_manager::s_instance = nullptr;
        std::filesystem::remove_all(m_directory);
    }

    auto save_(std::filesystem::path const& t_path) -> bool
    {
        m_manager->get_current_scene()->name = utils::register_string(t_path.string());
        return m_manager->save_current_scene().value_or(false);
    }

    std::unique_ptr<scene_manager> m_manager;
    scene*                         m_scene{};
    std::filesystem::path          m_directory;
};

namespace
{
auto expect_children(scene& t_scene, ecs::entity_handle t_parent, std::initializer_list<utils::string_id> t_names) -> void
{
    auto const* parent_info = t_scene.get_component<ecs::info_component>(t_parent);

    ASSERT_NE(parent_info, nullptr);
    EXPECT_EQ(parent_info->child_count, t_names.size());

    auto child = t_scene.get_child(t_parent);
    for (auto const name : t_names)
    {
        ASSERT_TRUE(child != ecs::kInvalidEntityHandle) << "Missing child";
        auto const* child_info = t_scene.get_component<ecs::info_component>(child);
        ASSERT_NE(child_info, nullptr);

        EXPECT_EQ(child_info->debug_name, name);
        EXPECT_TRUE(t_scene.get_parent(child) == t_parent);
        child = t_scene.get_next_sibling(child);
    }

    EXPECT_TRUE(child == ecs::kInvalidEntityHandle);
}

auto expect_component_equal(ecs::visibility_component const& t_expected, ecs::visibility_component const& t_actual) -> void
{
    EXPECT_EQ(t_actual.is_visible, t_expected.is_visible);
}

auto expect_component_equal(ecs::camera_component const& t_expected, ecs::camera_component const& t_actual) -> void
{
    EXPECT_EQ(t_actual.camera_type, t_expected.camera_type);
    EXPECT_FLOAT_EQ(t_actual.near_z, t_expected.near_z);
    EXPECT_FLOAT_EQ(t_actual.far_z, t_expected.far_z);
    EXPECT_FLOAT_EQ(t_actual.fov, t_expected.fov);
    EXPECT_FLOAT_EQ(t_actual.size, t_expected.size);
}

auto expect_component_equal(ecs::transform_component const& t_expected, ecs::transform_component const& t_actual) -> void
{
    for (int axis{0}; axis < 3; ++axis)
    {
        EXPECT_FLOAT_EQ(t_actual.position[axis], t_expected.position[axis]);
        EXPECT_FLOAT_EQ(t_actual.rotation[axis], t_expected.rotation[axis]);
    }
    EXPECT_FLOAT_EQ(t_actual.scale, t_expected.scale);
}

auto expect_component_equal(ecs::editor_camera_controller_component const& t_expected, ecs::editor_camera_controller_component const& t_actual) -> void
{
    EXPECT_FLOAT_EQ(t_actual.move_speed, t_expected.move_speed);
    EXPECT_FLOAT_EQ(t_actual.look_sensitivity, t_expected.look_sensitivity);
}

auto expect_component_equal(ecs::mesh_renderer_component const& t_expected, ecs::mesh_renderer_component const& t_actual) -> void
{
    EXPECT_EQ(t_actual.mesh_id, t_expected.mesh_id);
    EXPECT_EQ(t_actual.material_id, t_expected.material_id);
}

auto expect_component_equal(ecs::light_component const& t_expected, ecs::light_component const& t_actual) -> void
{
    EXPECT_EQ(t_actual.color, t_expected.color);
    EXPECT_FLOAT_EQ(t_actual.ambient_factor, t_expected.ambient_factor);
    EXPECT_FLOAT_EQ(t_actual.specular_factor, t_expected.specular_factor);
}

template<ecs::component T>
auto expect_restored_component(scene& t_original_scene, ecs::entity_handle t_original_entity, scene& t_loaded_scene, ecs::entity_handle t_loaded_entity) -> void
{
    if (!t_original_scene.has_component(t_original_entity, T::kType))
    {
        return;
    }

    ASSERT_TRUE(t_loaded_scene.has_component(t_loaded_entity, T::kType));

    auto const* expected = t_original_scene.get_component<T>(t_original_entity);
    auto const* actual   = t_loaded_scene.get_component<T>(t_loaded_entity);

    ASSERT_NE(expected, nullptr);
    ASSERT_NE(actual, nullptr);

    expect_component_equal(*expected, *actual);
}
}// namespace

TEST_F(scene_serialization_test, WritesEntityOrderAndRemapsChildrenAcrossRetiredSlots)
{
    auto const retired = m_scene->new_entity();
    auto const gap     = m_scene->new_entity();
    auto const parent  = m_scene->new_entity(m_scene->scene_root, utils::register_string("Parent"));
    ASSERT_TRUE(m_scene->retire_entity(gap));
    ASSERT_TRUE(m_scene->retire_entity(retired));

    auto const child = m_scene->new_entity(parent, utils::register_string("Child"));
    ASSERT_EQ(child.index, retired.index);
    ASSERT_NE(child.version, retired.version);
    ASSERT_LT(child.index, parent.index);
    auto* camera = m_scene->add_component(child, ecs::camera_component{.view_proj = glm::mat4{2.0F}});
    ASSERT_NE(camera, nullptr);
    camera->frustum_planes.fill(glm::vec4{2.0F});
    ASSERT_NE(m_scene->add_component(child, ecs::transform_component{.position = {42.0F, 3.0F, -1.0F}}), nullptr);
    ASSERT_TRUE(m_scene->set_active_camera(child));

    auto const path = m_directory / "test.yaml";
    ASSERT_TRUE(save_(path));

    std::ifstream file(path);
    auto const    tree     = utils::yaml::parse(file);
    auto const    document = tree.crootref();
    auto const    entities = document["scene"];
    ASSERT_EQ(entities.num_children(), 3U);
    EXPECT_EQ((utils::yaml::read_array<ecs::entity_index, 1>(entities[0]["info"]["children"])), (std::array<ecs::entity_index, 1>{2U}));
    EXPECT_EQ(utils::yaml::scalar(entities[1]["info"]["debugName"]), "Child");
    EXPECT_FALSE(entities[1]["info"].find_child("graphHandle").readable());
    EXPECT_EQ((utils::yaml::read_array<float, 3>(entities[1]["transform"]["position"])), (std::array{42.0F, 3.0F, -1.0F}));
    EXPECT_FALSE(entities[1]["camera"].find_child("viewProj").readable());
    EXPECT_FALSE(entities[1]["camera"].find_child("frustumPlanes").readable());
    EXPECT_EQ(utils::yaml::scalar(entities[2]["info"]["debugName"]), "Parent");
    EXPECT_EQ((utils::yaml::read_array<ecs::entity_index, 1>(entities[2]["info"]["children"])), (std::array<ecs::entity_index, 1>{1U}));
    EXPECT_EQ(utils::yaml::read<ecs::entity_index>(document["activeCamera"]), 1U);

    auto* loaded = m_manager->load_scene(path.string());
    ASSERT_NE(loaded, nullptr);
    auto const restored_child  = loaded->get_entity_at_index(1U);
    auto const restored_parent = loaded->get_entity_at_index(2U);
    EXPECT_TRUE(loaded->get_parent(restored_child) == restored_parent);
    EXPECT_TRUE(loaded->get_child(restored_parent) == restored_child);
    EXPECT_TRUE(loaded->active_camera == restored_child);

    auto const* restored_camera = loaded->get_component<ecs::camera_component>(restored_child);
    ASSERT_NE(restored_camera, nullptr);
    ecs::camera_component const defaults{};
    EXPECT_EQ(restored_camera->view_proj, defaults.view_proj);
    EXPECT_EQ(restored_camera->frustum_planes, defaults.frustum_planes);
}

TEST_F(scene_serialization_test, WritesRootOnlyAndTruncatesExistingFile)
{
    auto const path = m_directory / "root.yaml";
    {
        std::ofstream old{path};
        old << std::string(4096, 'x');
    }

    ASSERT_TRUE(save_(path));

    std::ifstream file(path);
    auto const    tree     = utils::yaml::parse(file);
    auto const    document = tree.crootref();
    auto const    entities = document["scene"];
    ASSERT_EQ(entities.num_children(), 1U);
    EXPECT_EQ(utils::yaml::scalar(entities[0]["info"]["debugName"]), "SceneRoot");
    EXPECT_EQ(entities[0]["info"]["children"].num_children(), 0U);
    EXPECT_TRUE(document["activeCamera"].val_is_null());
    EXPECT_LT(std::filesystem::file_size(path), 4096U);
}

TEST_F(scene_serialization_test, ReportsMissingSceneAndOpenFailure)
{
    scene_manager empty_manager;
    auto const    missing = empty_manager.save_current_scene();
    ASSERT_FALSE(missing);
    EXPECT_EQ(missing.error(), make_error_code(scene_errc::kNoCurrentScene));
    EXPECT_FALSE(std::filesystem::exists(m_directory / "missing.yaml"));
    EXPECT_FALSE(save_(m_directory / "absent" / "fail.yaml"));
    EXPECT_EQ(m_manager->load_scene((m_directory / "missing.yaml").string()), nullptr);
    EXPECT_EQ(m_manager->get_current_scene(), m_scene);
}

TEST_F(scene_serialization_test, WorkerSavesCapturedSceneAfterLiveSceneChanges)
{
    auto const path   = m_directory / "snapshot.yaml";
    m_scene->name     = utils::register_string(path.string());
    auto const entity = m_scene->new_entity();
    ASSERT_NE(m_scene->add_component(entity, ecs::transform_component{.position = {3.0F, 0.0F, 0.0F}}), nullptr);

    auto snapshot = m_scene->take_snapshot();
    ASSERT_TRUE(snapshot);

    ASSERT_TRUE(m_scene->retire_entity(entity));
    m_scene->name = utils::register_string((m_directory / "renamed.yaml").string());

    auto save = std::async(std::launch::async, [snapshot = *snapshot] {
        return scene_manager::save_scene_snapshot(*snapshot);
    });
    ASSERT_TRUE(save.get().value_or(false));
    EXPECT_FALSE(std::filesystem::exists(m_directory / "renamed.yaml"));

    std::ifstream file(path);
    auto const    tree     = utils::yaml::parse(file);
    auto const    document = tree.crootref();
    auto const    entities = document["scene"];
    ASSERT_EQ(entities.num_children(), 2U);
    EXPECT_FLOAT_EQ(utils::yaml::read<float>(entities[1]["transform"]["position"][0]), 3.0F);
}

TEST_F(scene_serialization_test, DefaultEditorCameraRoundTripsWithoutDuplication)
{
    m_scene                = scene_manager::get().create_scene("Scene", true);
    auto* transform        = m_scene->get_mutable_component<ecs::transform_component>(m_scene->active_camera);
    auto* controller       = m_scene->get_mutable_component<ecs::editor_camera_controller_component>(m_scene->active_camera);
    transform->position    = {1.0F, 2.0F, 3.0F};
    transform->rotation    = {-25.0F, 40.0F, 0.0F};
    controller->move_speed = 12.0F;
    auto const path        = m_directory / "editor-camera.yaml";
    ASSERT_TRUE(save_(path));

    auto* loaded = scene_manager::get().load_scene(path.string());

    ASSERT_NE(loaded, nullptr);
    EXPECT_EQ(scene_manager::get().get_current_scene(), loaded);
    EXPECT_EQ(loaded->get_entity_pool_size(), 2U);
    expect_children(*loaded, loaded->scene_root, {"Editor Camera"_sid});
    auto const camera = loaded->active_camera;
    EXPECT_TRUE(camera == loaded->get_child(loaded->scene_root));
    expect_restored_component<ecs::camera_component>(*m_scene, m_scene->active_camera, *loaded, camera);
    expect_restored_component<ecs::transform_component>(*m_scene, m_scene->active_camera, *loaded, camera);
    expect_restored_component<ecs::editor_camera_controller_component>(*m_scene, m_scene->active_camera, *loaded, camera);
}

TEST_F(scene_serialization_test, LoadPreservesSiblingOrderAndLinksAtEveryDepth)
{
    auto const a = m_scene->new_entity(m_scene->scene_root, "A"_sid);
    m_scene->new_entity(m_scene->scene_root, "B"_sid);
    m_scene->new_entity(m_scene->scene_root, "C"_sid);
    m_scene->new_entity(a, "D"_sid);

    auto const e = m_scene->new_entity(a, "E"_sid);
    m_scene->new_entity(e, "F"_sid);
    m_scene->new_entity(e, "G"_sid);

    auto const path = m_directory / "order.yaml";

    ASSERT_TRUE(save_(path));

    auto* loaded = scene_manager::get().load_scene(path.string());

    ASSERT_NE(loaded, nullptr);

    expect_children(*loaded, loaded->scene_root, {"C"_sid, "B"_sid, "A"_sid});

    auto const loaded_c = loaded->get_child(loaded->scene_root);
    auto const loaded_b = loaded->get_next_sibling(loaded_c);
    auto const loaded_a = loaded->get_next_sibling(loaded_b);
    expect_children(*loaded, loaded_a, {"E"_sid, "D"_sid});

    auto const loaded_e = loaded->get_child(loaded_a);
    expect_children(*loaded, loaded_e, {"G"_sid, "F"_sid});

    // Removing a middle sibling also exercises the restored previous-sibling link.
    ASSERT_TRUE(loaded->retire_entity(loaded_b));

    expect_children(*loaded, loaded->scene_root, {"C"_sid, "A"_sid});

    ASSERT_TRUE(loaded->retire_entity(loaded->get_child(loaded_a)));

    expect_children(*loaded, loaded_a, {"D"_sid});

    auto const added = loaded->new_entity(loaded_a, "H"_sid);

    ASSERT_TRUE(added != ecs::kInvalidEntityHandle);

    expect_children(*loaded, loaded_a, {"H"_sid, "D"_sid});
}

TEST_F(scene_serialization_test, LoadPreservesRootOnlyScene)
{
    auto const path = m_directory / "root-only.yaml";

    ASSERT_TRUE(save_(path));

    auto* loaded = scene_manager::get().load_scene(path.string());

    ASSERT_NE(loaded, nullptr);
    EXPECT_TRUE(loaded->get_child(loaded->scene_root) == ecs::kInvalidEntityHandle);
    EXPECT_EQ(loaded->get_component<ecs::info_component>(loaded->scene_root)->child_count, 0U);
    EXPECT_EQ(loaded->get_component<ecs::info_component>(loaded->scene_root)->debug_name, "SceneRoot"_sid);
}

TEST_F(scene_serialization_test, LoadRestoresEveryImplementedComponentInEntityOrder)
{
    auto const a = m_scene->new_entity(m_scene->scene_root, "A"_sid);
    auto const b = m_scene->new_entity(m_scene->scene_root, "B"_sid);
    auto const c = m_scene->new_entity(a, "C"_sid);

    ecs::camera_component const camera_b{
        .camera_type = ecs::camera_type::kOrtho,
        .near_z      = 0.25F,
        .far_z       = 500.0F,
        .fov         = 75.0F,
        .size        = 22.0F,
    };
    ecs::camera_component const camera_c{
        .camera_type = ecs::camera_type::kPerspective,
        .near_z      = 0.5F,
        .far_z       = 1000.0F,
        .fov         = 90.0F,
        .size        = 3.0F,
    };

    ecs::transform_component const transform_a{
        .position = {1.0F, 2.0F, 3.0F},
        .rotation = {4.0F, 5.0F, 6.0F},
        .scale    = 7.0F,
    };
    ecs::transform_component const transform_b{
        .position = {9.0F, 8.0F, 7.0F},
        .rotation = {6.0F, 5.0F, 4.0F},
        .scale    = 3.0F,
    };

    ecs::editor_camera_controller_component const controller_c{.move_speed = 17.0F, .look_sensitivity = 0.75F};

    ecs::mesh_renderer_component const mesh_b{.mesh_id = utils::register_string("mesh.Panel"), .material_id = utils::register_string("material.Suzanne")};
    ecs::mesh_renderer_component const mesh_c{.mesh_id = utils::register_string("mesh.Block")};

    ASSERT_NE(m_scene->add_component(a, ecs::visibility_component{.is_visible = false}), nullptr);
    ASSERT_NE(m_scene->add_component(c, ecs::visibility_component{.is_visible = true}), nullptr);
    ASSERT_NE(m_scene->add_component(b, camera_b), nullptr);
    ASSERT_NE(m_scene->add_component(c, camera_c), nullptr);
    ASSERT_NE(m_scene->add_component(a, transform_a), nullptr);
    ASSERT_NE(m_scene->add_component(b, transform_b), nullptr);
    ASSERT_NE(m_scene->add_component(c, controller_c), nullptr);
    ASSERT_NE(m_scene->add_component(b, mesh_b), nullptr);
    ASSERT_NE(m_scene->add_component(c, mesh_c), nullptr);
    ASSERT_NE(m_scene->add_component(c, ecs::light_component{.color = {0.4F, 0.2F, 1.0F}, .ambient_factor = 0.5F}), nullptr);
    ASSERT_TRUE(m_scene->set_active_camera(c));

    auto const path = m_directory / "components.yaml";

    ASSERT_TRUE(save_(path));

    auto* loaded = scene_manager::get().load_scene(path.string());

    ASSERT_NE(loaded, nullptr);
    EXPECT_EQ(loaded->active_camera.index, 3U);
    EXPECT_EQ(loaded->active_camera.version, 0U);

    std::array<ecs::entity_handle, 3U> const originals_in_entity_order{a, b, c};
    for (ecs::entity_index i{1U}; i <= originals_in_entity_order.size(); ++i)
    {
        SCOPED_TRACE(i);
        auto const original      = originals_in_entity_order[i - 1U];
        auto const restored      = loaded->get_entity_at_index(i);
        auto const original_mask = m_scene->get_entity_data_by_index(original.index)->component_mask;
        EXPECT_EQ(loaded->get_entity_data_by_index(i)->component_mask, original_mask);

        expect_restored_component<ecs::visibility_component>(*m_scene, original, *loaded, restored);
        expect_restored_component<ecs::camera_component>(*m_scene, original, *loaded, restored);
        expect_restored_component<ecs::transform_component>(*m_scene, original, *loaded, restored);
        expect_restored_component<ecs::editor_camera_controller_component>(*m_scene, original, *loaded, restored);
        expect_restored_component<ecs::mesh_renderer_component>(*m_scene, original, *loaded, restored);
        expect_restored_component<ecs::light_component>(*m_scene, original, *loaded, restored);
    }
}

TEST_F(scene_serialization_test, LoadsNamedMeshAndMaterialFromYaml)
{
    auto const path = m_directory / "handwritten.yaml";
    {
        std::ofstream file(path);
        file << R"(scene:
  - info: {debugName: SceneRoot, children: [1]}
  - info: {debugName: Suzanne}
    transform:
      position: [0.33, 22.222, 4.1254]
      scale: 2
    mesh_renderer:
      mesh: mesh.Suzanne
      material: material.Suzanne
)";
    }

    auto* loaded = m_manager->load_scene(path.string());
    ASSERT_NE(loaded, nullptr);
    auto const  handle = loaded->get_entity_at_index(1U);
    auto const* mesh   = loaded->get_component<ecs::mesh_renderer_component>(handle);
    ASSERT_NE(mesh, nullptr);
    EXPECT_EQ(mesh->mesh_id, "mesh.Suzanne"_sid);
    EXPECT_EQ(mesh->material_id, "material.Suzanne"_sid);
    EXPECT_EQ(utils::get_string_from_id(mesh->mesh_id), "mesh.Suzanne");
    auto const* transform = loaded->get_component<ecs::transform_component>(handle);
    ASSERT_NE(transform, nullptr);
    EXPECT_EQ(transform->position, glm::vec3(0.33F, 22.222F, 4.1254F));
    EXPECT_FLOAT_EQ(transform->scale, 2.0F);
}

TEST_F(scene_serialization_test, InvalidSceneShapeOrHierarchyLeavesCurrentSceneUnchanged)
{
    auto const path = m_directory / "invalid.yaml";
    for (auto const yaml : {
             "scene: {}",
             "scene: [{info: {debugName: Root, children: [1, 1]}}, {info: {debugName: Child}}]",
             "scene: [{info: {debugName: Root, children: [2]}}, {info: {debugName: Child}}]",
             "scene: [{info: {debugName: Root}}, {info: {debugName: Orphan}}]",
         })
    {
        SCOPED_TRACE(yaml);
        std::ofstream(path) << yaml;
        EXPECT_EQ(m_manager->load_scene(path.string()), nullptr);
        EXPECT_EQ(m_manager->get_current_scene(), m_scene);
    }
}

TEST_F(scene_serialization_test, LoadedViewsFollowSubtreeRetirementAndEntityReuse)
{
    auto const                     branch   = m_scene->new_entity(m_scene->scene_root, "Branch"_sid);
    auto const                     camera   = m_scene->new_entity(branch, "Camera"_sid);
    auto const                     survivor = m_scene->new_entity(m_scene->scene_root, "Survivor"_sid);
    ecs::camera_component const    branch_camera{.fov = 75.0F};
    ecs::camera_component const    survivor_camera{.fov = 65.0F};
    ecs::transform_component const transform{.position = {10.0F, 0.0F, 0.0F}};
    ASSERT_NE(m_scene->add_component(camera, branch_camera), nullptr);
    ASSERT_NE(m_scene->add_component(camera, transform), nullptr);
    ASSERT_NE(m_scene->add_component(survivor, survivor_camera), nullptr);
    ASSERT_NE(m_scene->add_component(survivor, transform), nullptr);
    ASSERT_TRUE(m_scene->set_active_camera(camera));
    auto const path = m_directory / "view-lifecycle.yaml";
    ASSERT_TRUE(save_(path));

    auto* loaded = scene_manager::get().load_scene(path.string());
    ASSERT_NE(loaded, nullptr);
    auto const         loaded_survivor = loaded->get_child(loaded->scene_root);
    auto const         loaded_branch   = loaded->get_next_sibling(loaded_survivor);
    auto const         old_camera      = loaded->active_camera;
    std::vector<float> observed_fovs;

    for (auto [camera_component, transform_component] : ecs::view<ecs::read<ecs::camera_component>, ecs::write<ecs::transform_component>>{loaded})
    {
        observed_fovs.push_back(camera_component->fov);
        transform_component->position.x += camera_component->fov;
    }

    std::vector<float> const expected_before_removal{75.0F, 65.0F};
    EXPECT_EQ(observed_fovs, expected_before_removal);
    EXPECT_FLOAT_EQ(loaded->get_component<ecs::transform_component>(loaded_survivor)->position.x, 75.0F);
    EXPECT_FLOAT_EQ(loaded->get_component<ecs::transform_component>(old_camera)->position.x, 85.0F);

    ASSERT_TRUE(loaded->retire_entity(loaded_branch));
    observed_fovs.clear();
    for (auto [camera_component, transform_component] : ecs::view<ecs::read<ecs::camera_component, ecs::transform_component>>{loaded})
    {
        observed_fovs.push_back(camera_component->fov);
        EXPECT_FLOAT_EQ(transform_component->position.x, 75.0F);
    }

    std::vector<float> const expected_after_removal{65.0F};
    EXPECT_EQ(observed_fovs, expected_after_removal);
    EXPECT_TRUE(loaded->active_camera == ecs::kInvalidEntityHandle);
    EXPECT_EQ(loaded->get_component<ecs::camera_component>(old_camera), nullptr);

    auto const replacement = loaded->new_entity(loaded_survivor, "Replacement"_sid);
    ASSERT_EQ(replacement.index, old_camera.index);
    ASSERT_NE(replacement.version, old_camera.version);
    EXPECT_FALSE(loaded->has_component(replacement, ecs::component_type::kCamera));
    ASSERT_NE(loaded->add_component(replacement, ecs::camera_component{.fov = 95.0F}), nullptr);
    ASSERT_NE(loaded->add_component(replacement, transform), nullptr);

    observed_fovs.clear();
    for (auto [camera_component] : ecs::view<ecs::read<ecs::camera_component>>{loaded})
    {
        observed_fovs.push_back(camera_component->fov);
    }

    std::vector<float> const expected_after_reuse{95.0F, 65.0F};
    EXPECT_EQ(observed_fovs, expected_after_reuse);
    EXPECT_EQ(loaded->get_component<ecs::camera_component>(old_camera), nullptr);
}

TEST_F(scene_serialization_test, EditedLoadedScenesCanBeSavedAndLoadedAgain)
{
    auto const                     camera = m_scene->new_entity(m_scene->scene_root, "Camera"_sid);
    ecs::camera_component const    original_camera{.fov = 31.0F};
    ecs::transform_component const original_transform{.position = {3.0F, 0.0F, 0.0F}};
    ASSERT_NE(m_scene->add_component(camera, original_camera), nullptr);
    ASSERT_NE(m_scene->add_component(camera, original_transform), nullptr);
    ASSERT_TRUE(m_scene->set_active_camera(camera));
    auto const first_path = m_directory / "original.yaml";
    ASSERT_TRUE(save_(first_path));
    auto* loaded = scene_manager::get().load_scene(first_path.string());
    ASSERT_NE(loaded, nullptr);

    auto const loaded_camera    = loaded->active_camera;
    auto*      camera_component = loaded->get_mutable_component<ecs::camera_component>(loaded_camera);
    ASSERT_NE(camera_component, nullptr);
    camera_component->fov                = 48.0F;
    auto const                     child = loaded->new_entity(loaded_camera, "CreatedAfterLoad"_sid);
    ecs::transform_component const child_transform{.position = {17.0F, 0.0F, 0.0F}};
    ASSERT_NE(loaded->add_component(child, child_transform), nullptr);
    for (auto [transform] : ecs::view<ecs::write<ecs::transform_component>>{loaded})
    {
        transform->position.x *= 2.0F;
    }
    auto const second_path = m_directory / "edited.yaml";
    ASSERT_TRUE(save_(second_path));

    auto* reloaded = scene_manager::get().load_scene(second_path.string());

    ASSERT_NE(reloaded, nullptr);
    auto const reloaded_camera = reloaded->active_camera;
    auto const reloaded_child  = reloaded->get_child(reloaded_camera);
    ASSERT_TRUE(reloaded_child != ecs::kInvalidEntityHandle);
    auto const* restored_camera = reloaded->get_component<ecs::camera_component>(reloaded_camera);
    ASSERT_NE(restored_camera, nullptr);
    EXPECT_FLOAT_EQ(restored_camera->fov, 48.0F);
    EXPECT_EQ(reloaded->get_component<ecs::info_component>(reloaded_child)->debug_name, "CreatedAfterLoad"_sid);
    EXPECT_TRUE(reloaded->get_parent(reloaded_child) == reloaded_camera);
    EXPECT_EQ(reloaded->get_component<ecs::info_component>(reloaded_camera)->child_count, 1U);

    std::vector<float> positions;
    for (auto [transform] : ecs::view<ecs::read<ecs::transform_component>>{reloaded})
    {
        positions.push_back(transform->position.x);
    }

    std::vector<float> const expected_positions{6.0F, 34.0F};
    EXPECT_EQ(positions, expected_positions);
}

}// namespace polos::scene
