///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/scene/scene_util.hpp"

#include "polos/ecs/components/camera_component.hpp"
#include "polos/ecs/components/info_component.hpp"
#include "polos/ecs/components/light_component.hpp"
#include "polos/ecs/components/mesh_renderer_component.hpp"
#include "polos/ecs/components/transform_component.hpp"
#include "polos/rendering/cache/mesh_cache.hpp"
#include "polos/rendering/cache/model_cache.hpp"
#include "polos/scene/scene.hpp"
#include "polos/scene/scene_manager.hpp"
#include "polos/utils/assert.hpp"
#include "polos/utils/string_id.hpp"
#include "polos/utils/string_map.hpp"
#include "polos/utils/triplet.hpp"

#include <imgui.h>

#include <array>
#include <cstdint>
#include <format>
#include <map>

namespace polos::scene
{

namespace
{
// {Dimension, meshHandle}
std::map<utils::pair<float const, float const>, resource::resource_id>                 g_quad_registry;
std::map<utils::triplet<float const, float const, float const>, resource::resource_id> g_cuboid_registry;
}// namespace

auto new_entity(ecs::entity_handle const t_parent, utils::string_id const t_name) -> ecs::entity_handle
{
    return scene_manager::get().get_current_scene()->new_entity(t_parent, t_name);
}

auto retire_entity(ecs::entity_handle const t_parent) -> bool
{
    return scene_manager::get().get_current_scene()->retire_entity(t_parent);
}

auto create_textured_quad(quad_details const& t_details, ecs::entity_handle const t_parent) -> ecs::entity_handle
{
    auto const name_hash = utils::register_string(t_details.name);
    auto const quad      = new_entity(t_parent, name_hash);

    {
        auto* transform     = add_component_transform(quad);
        transform->position = t_details.position;
        transform->rotation = t_details.rotation;
        transform->scale    = t_details.scale;
    }

    auto const            pair_key    = utils::make_pair(t_details.dimensions.x, t_details.dimensions.y);
    bool                  quad_cached = g_quad_registry.contains(pair_key);
    resource::resource_id mesh_id     = quad_cached ? g_quad_registry.at(pair_key) : 0;

    if (!quad_cached)
    {
        static constexpr std::array kCorners{
            glm::vec2{0.0F, 0.0F},
            glm::vec2{1.0F, 0.0F},
            glm::vec2{1.0F, 1.0F},
            glm::vec2{0.0F, 1.0F},
        };
        rendering::mesh_primitive_data quad_mesh;
        quad_mesh.name = t_details.name;
        quad_mesh.primitive_vertices.reserve(kCorners.size());
        for (auto const& tex_coord : kCorners)
        {
            quad_mesh.primitive_vertices.push_back(
                rendering::mesh_vertex{
                    .position  = glm::vec3((tex_coord - glm::vec2(0.5F)) * t_details.dimensions, 0.0F),
                    .normal    = {0.0F, 0.0F, 1.0F},
                    .tangent   = {1.0F, 0.0F, 0.0F, 1.0F},
                    .tex_coord = tex_coord * t_details.tiling_factor,
                });
        }
        quad_mesh.primitive_indices = {0U, 1U, 2U, 2U, 3U, 0U};
        quad_mesh.material          = t_details.material;

        mesh_id = g_quad_registry[pair_key] = rendering::mesh_cache::get().add_mesh(
            utils::register_string(std::format("mesh.Quad-{}-{}", t_details.dimensions.x, t_details.dimensions.y)), quad_mesh);
    }

    {
        auto* mesh_renderer        = add_component_mesh_renderer(quad);
        mesh_renderer->mesh_id     = mesh_id;
        mesh_renderer->material_id = t_details.material;
    }

    return quad;
}

auto create_textured_cuboid(cuboid_details const& t_details, ecs::entity_handle const t_parent) -> ecs::entity_handle
{
    auto const& dimensions = t_details.dimensions;
    auto const  cuboid     = new_entity(t_parent, utils::register_string(t_details.name));

    {
        auto* transform     = add_component_transform(cuboid);
        transform->position = t_details.position;
        transform->rotation = t_details.rotation;
        transform->scale    = t_details.scale;
    }

    auto const            key    = utils::make_triplet(dimensions.x, dimensions.y, dimensions.z);
    auto const            cached = g_cuboid_registry.find(key);
    auto&                 meshes = rendering::mesh_cache::get();
    resource::resource_id mesh_id{};

    if (cached != g_cuboid_registry.end() && meshes.has_mesh(cached->second))
    {
        mesh_id = cached->second;
    }
    else
    {
        static constexpr std::array kCorners{
            glm::vec3{-0.5F, -0.5F, 0.5F},
            glm::vec3{0.5F, -0.5F, 0.5F},
            glm::vec3{0.5F, 0.5F, 0.5F},
            glm::vec3{-0.5F, 0.5F, 0.5F},
            glm::vec3{-0.5F, -0.5F, -0.5F},
            glm::vec3{0.5F, -0.5F, -0.5F},
            glm::vec3{0.5F, 0.5F, -0.5F},
            glm::vec3{-0.5F, 0.5F, -0.5F},
        };
        static constexpr std::array kFaces{
            std::array{4U, 0U, 3U, 7U},
            std::array{4U, 5U, 1U, 0U},
            std::array{0U, 1U, 2U, 3U},
            std::array{3U, 2U, 6U, 7U},
            std::array{5U, 4U, 7U, 6U},
            std::array{1U, 5U, 6U, 2U},
        };
        static constexpr std::array kTexCoords{
            glm::vec2{0.0F, 0.0F},
            glm::vec2{1.0F, 0.0F},
            glm::vec2{1.0F, 1.0F},
            glm::vec2{0.0F, 1.0F},
        };
        static constexpr std::array kIndices{0U, 1U, 2U, 2U, 3U, 0U};

        rendering::mesh_primitive_data cuboid_mesh{
            .name     = std::format("mesh.Cuboid-{}-{}-{}", dimensions.x, dimensions.y, dimensions.z),
            .material = t_details.material,
        };
        cuboid_mesh.primitive_vertices.reserve(kFaces.size() * kTexCoords.size());
        cuboid_mesh.primitive_indices.reserve(kFaces.size() * kIndices.size());

        for (auto const& face : kFaces)
        {
            auto const  first_vertex = static_cast<std::uint32_t>(cuboid_mesh.primitive_vertices.size());
            auto const& origin       = kCorners[face[0]];
            auto const  tangent      = kCorners[face[1]] - origin;
            auto const  normal       = glm::cross(tangent, kCorners[face[3]] - origin);

            for (std::size_t i{0U}; i < face.size(); ++i)
            {
                cuboid_mesh.primitive_vertices.push_back({
                    .position  = kCorners[face[i]] * dimensions,
                    .normal    = normal,
                    .tangent   = glm::vec4(tangent, 1.0F),
                    .tex_coord = kTexCoords[i] * t_details.tiling_factor,
                });
            }

            for (auto const index : kIndices)
            {
                cuboid_mesh.primitive_indices.push_back(first_vertex + index);
            }
        }

        mesh_id = g_cuboid_registry[key] = meshes.add_mesh(utils::register_string(cuboid_mesh.name), cuboid_mesh);
    }

    {
        auto* mesh_renderer        = add_component_mesh_renderer(cuboid);
        mesh_renderer->mesh_id     = mesh_id;
        mesh_renderer->material_id = t_details.material;
    }

    return cuboid;
}

auto create_light_source(light_details const& t_details, ecs::entity_handle const t_parent) -> ecs::entity_handle
{
    auto const name_hash = utils::register_string(t_details.name);
    auto const entity    = new_entity(t_parent, name_hash);

    get_component_info(entity)->debug_name = name_hash;

    {
        auto* transform     = add_component_transform(entity);
        transform->position = t_details.position;
        transform->rotation = t_details.rotation;
        transform->scale    = t_details.scale;
    }

    {
        auto* light            = add_component_light(entity);
        light->color           = t_details.color;
        light->ambient_factor  = t_details.ambient_factor;
        light->specular_factor = t_details.specular_factor;
        light->is_sky          = false;
    }

    return entity;
}

auto create_model(model_details const& t_details, ecs::entity_handle const t_parent) -> ecs::entity_handle
{
    auto const name_hash = utils::register_string(t_details.name);

    auto const* model = rendering::model_cache::get().get_model(t_details.model_id);
    PL_ASSERT(nullptr != model, "Invalid model id");

    auto const entity = new_entity(t_parent, name_hash);

    {
        auto* transform     = add_component_transform(entity);
        transform->position = t_details.position;
        transform->rotation = t_details.rotation;
        transform->scale    = t_details.scale;
    }

    std::vector<utils::pair<std::size_t, ecs::entity_handle>> pending;
    pending.reserve(model->nodes.size());

    // Stack order attaches siblings in reverse because NewEntity prepends them.
    for (auto const root : model->root_nodes)
    {
        pending.push_back({.first = root, .second = entity});
    }

    while (!pending.empty())
    {
        auto const [index, node_parent] = pending.back();
        pending.pop_back();
        auto const& node        = model->nodes[index];
        auto const  name        = node.name.empty() ? "Node." + std::to_string(index) : node.name;
        auto        node_entity = new_entity(node_parent, utils::register_string(name));

        {
            auto* transform     = add_component_transform(node_entity);
            transform->position = node.position;
            transform->rotation = glm::degrees(glm::eulerAngles(node.rotation));
            transform->scale    = node.scale;
        }

        if (node.mesh_index)
        {
            auto const& mesh = model->meshes[*node.mesh_index];
            for (auto const primitive_id : mesh.primitives)
            {
                auto const* primitive = rendering::mesh_cache::get().get_mesh(primitive_id);
                PL_ASSERT(nullptr != primitive, "MeshPrimitive not found in cache! Loadin");

                auto primitive_entity = new_entity(node_entity, primitive->name);
                add_component_transform(primitive_entity);
                {
                    auto* mesh_renderer        = add_component_mesh_renderer(primitive_entity);
                    mesh_renderer->mesh_id     = primitive_id;
                    mesh_renderer->material_id = primitive->material;
                }
            }
        }

        for (auto const child : node.children)
        {
            pending.push_back({.first = child, .second = node_entity});
        }
    }

    return entity;
}

auto create_camera(camera_details const& t_details, ecs::entity_handle const t_parent) -> ecs::entity_handle
{
    auto const name_hash = utils::register_string(t_details.name);
    auto const entity    = new_entity(t_parent, name_hash);

    {
        auto* transform     = add_component_transform(entity);
        transform->position = t_details.position;
        transform->rotation = t_details.rotation;
        transform->scale    = t_details.scale;
    }
    {
        auto* camera        = add_component_camera(entity);
        camera->camera_type = t_details.camera_type;
        camera->near_z      = t_details.near_z;
        camera->far_z       = t_details.far_z;

        switch (t_details.camera_type)
        {
            case ecs::camera_type::kPerspective: camera->fov = t_details.fov; break;
            case ecs::camera_type::kOrtho: camera->size = t_details.size; break;
        }
    }

    return entity;
}

auto create_sky_light(sky_light_details const& t_details) -> ecs::entity_handle
{
    auto const name_hash = utils::register_string("SkyLight");
    auto const entity    = new_entity(ecs::entity_handle{.index = 0U, .version = 0U}, name_hash);

    {
        auto* transform     = add_component_transform(entity);
        transform->position = {0.0F, 1000.0F, 0.0F};
        transform->rotation = {0.0F, 0.0F, 0.0F};
        transform->scale    = {1.0F};
    }
    {
        auto* light            = add_component_light(entity);
        light->color           = t_details.color;
        light->ambient_factor  = t_details.ambient_factor;
        light->specular_factor = t_details.specular_factor;
        light->is_sky          = true;
    }

    return entity;
}

auto add_component_camera(ecs::entity_handle const t_entity) -> ecs::camera_component*
{
    auto* scene = scene_manager::get().get_current_scene();
    return scene->add_component(t_entity, ecs::camera_component{});
}

auto get_component_camera(ecs::entity_handle const t_entity) -> ecs::camera_component*
{
    auto* scene = scene_manager::get().get_current_scene();
    return scene->get_mutable_component<ecs::camera_component>(t_entity);
}

auto get_const_component_camera(ecs::entity_handle const t_entity) -> ecs::camera_component const*
{
    auto* scene = scene_manager::get().get_current_scene();
    return scene->get_component<ecs::camera_component>(t_entity);
}

auto add_component_mesh_renderer(ecs::entity_handle const t_entity) -> ecs::mesh_renderer_component*
{
    auto* scene = scene_manager::get().get_current_scene();
    return scene->add_component(t_entity, ecs::mesh_renderer_component{});
}

auto get_component_mesh_renderer(ecs::entity_handle const t_entity) -> ecs::mesh_renderer_component*
{
    auto* scene = scene_manager::get().get_current_scene();
    return scene->get_mutable_component<ecs::mesh_renderer_component>(t_entity);
}

auto get_const_component_mesh_renderer(ecs::entity_handle const t_entity) -> ecs::mesh_renderer_component const*
{
    auto* scene = scene_manager::get().get_current_scene();
    return scene->get_component<ecs::mesh_renderer_component>(t_entity);
}

auto add_component_transform(ecs::entity_handle const t_entity) -> ecs::transform_component*
{
    auto* scene = scene_manager::get().get_current_scene();
    return scene->add_component(t_entity, ecs::transform_component{});
}

auto get_component_transform(ecs::entity_handle const t_entity) -> ecs::transform_component*
{
    auto* scene = scene_manager::get().get_current_scene();
    return scene->get_mutable_component<ecs::transform_component>(t_entity);
}

auto get_const_component_transform(ecs::entity_handle const t_entity) -> ecs::transform_component const*
{
    auto* scene = scene_manager::get().get_current_scene();
    return scene->get_component<ecs::transform_component>(t_entity);
}

auto get_component_info(ecs::entity_handle const t_entity) -> ecs::info_component*
{
    auto* scene = scene_manager::get().get_current_scene();
    return scene->get_mutable_component<ecs::info_component>(t_entity);
}

auto get_const_component_info(ecs::entity_handle const t_entity) -> ecs::info_component const*
{
    auto* scene = scene_manager::get().get_current_scene();
    return scene->get_component<ecs::info_component>(t_entity);
}

auto add_component_light(ecs::entity_handle const t_entity) -> ecs::light_component*
{
    auto* scene = scene_manager::get().get_current_scene();
    return scene->add_component(t_entity, ecs::light_component{});
}

auto get_component_light(ecs::entity_handle const t_entity) -> ecs::light_component*
{
    auto* scene = scene_manager::get().get_current_scene();
    return scene->get_mutable_component<ecs::light_component>(t_entity);
}

auto get_const_component_light(ecs::entity_handle const t_entity) -> ecs::light_component const*
{
    auto* scene = scene_manager::get().get_current_scene();
    return scene->get_component<ecs::light_component>(t_entity);
}

auto entity_at_index(ecs::entity_index const t_index) -> ecs::entity_handle
{
    auto* scene = scene_manager::get().get_current_scene();
    return scene->get_entity_at_index(t_index);
}

auto entity_data_at_index(ecs::entity_index const t_index) -> ecs::entity const*
{
    auto* scene = scene_manager::get().get_current_scene();
    return scene->get_entity_data_by_index(t_index);
}

auto debug_walk_entity_tree(ecs::entity_handle const t_root, ecs::entity_handle* t_selected_entity) -> void
{
    auto* scene = scene_manager::get().get_current_scene();
    if (scene == nullptr || !ecs::is_entity_valid(t_root) || scene->get_entity_at_index(t_root.index) != t_root)
    {
        return;
    }

    ImGui::SetNextWindowSize(ImVec2{360.0F, 420.0F}, ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Entity Tree", nullptr, ImGuiWindowFlags_NoTitleBar))
    {
        auto entity = t_root;
        while (ecs::is_entity_valid(entity))
        {
            auto const* info = scene->get_component<ecs::info_component>(entity);
            auto const  name = utils::get_string_from_id(info->debug_name);

            ImGui::PushID(static_cast<int>(entity.index));
            ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow;
            if (t_selected_entity != nullptr && entity == *t_selected_entity)
            {
                flags |= ImGuiTreeNodeFlags_Selected;
            }

            auto const is_open = name.empty() ? ImGui::TreeNodeEx("entity", flags, "Entity %u", entity.index)
                                              : ImGui::TreeNodeEx("entity", flags, "%.*s", static_cast<int>(name.size()), name.data());
            if (t_selected_entity != nullptr && ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen())
            {
                *t_selected_entity = entity;
            }
            if (info->is_tree_open != is_open)
            {
                scene->get_mutable_component<ecs::info_component>(entity)->is_tree_open = is_open;
            }

            auto const child = scene->get_child(entity);
            if (is_open && ecs::is_entity_valid(child))
            {
                entity = child;
                continue;
            }

            while (ecs::is_entity_valid(entity))
            {
                if (scene->get_component<ecs::info_component>(entity)->is_tree_open)
                {
                    ImGui::TreePop();
                }
                ImGui::PopID();

                if (entity == t_root)
                {
                    entity = ecs::kInvalidEntityHandle;
                    break;
                }

                auto const sibling = scene->get_next_sibling(entity);
                if (ecs::is_entity_valid(sibling))
                {
                    entity = sibling;
                    break;
                }

                entity = scene->get_parent(entity);
            }
        }
    }
    ImGui::End();
}

}// namespace polos::scene
