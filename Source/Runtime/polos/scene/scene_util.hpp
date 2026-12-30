///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_SCENE_SCENE_UTIL_HPP
#define POLOS_SCENE_SCENE_UTIL_HPP

#include "polos/ecs/components/camera_component.hpp"
#include "polos/ecs/entity.hpp"
#include "polos/polos_api.hpp"
#include "polos/rendering/common.hpp"
#include "polos/resource/common.hpp"

#include <glm/glm.hpp>

#include <string_view>

namespace polos::ecs
{
struct camera_component;
struct info_component;
struct light_component;
struct mesh_renderer_component;
struct transform_component;
}// namespace polos::ecs

/// Operations for current scene.
namespace polos::scene
{

auto POLOS_API new_entity(ecs::entity_handle t_parent = ecs::entity_handle{.index = 0U, .version = 0U}, utils::string_id t_name = "New Entity"_sid)
    -> ecs::entity_handle;
auto POLOS_API retire_entity(ecs::entity_handle t_parent) -> bool;

struct quad_details
{
    std::string_view       name{"New Quad"};
    glm::vec2              dimensions{1.0F, 1.0F};
    glm::vec3              position{0.0F};
    glm::vec3              rotation{0.0F};
    float                  scale{1.0F};
    rendering::resource_id material{rendering::kDefaultMaterial};
    glm::vec2              tiling_factor{1.0F};
};
auto POLOS_API create_textured_quad(quad_details const& t_details = {}, ecs::entity_handle t_parent = ecs::entity_handle{.index = 0U, .version = 0U})
    -> ecs::entity_handle;

struct cuboid_details
{
    std::string_view       name{"New Cuboid"};
    glm::vec3              dimensions{1.0F, 1.0F, 1.0F};
    glm::vec3              position{0.0F};
    glm::vec3              rotation{0.0F};
    float                  scale{1.0F};
    rendering::resource_id material{rendering::kDefaultMaterial};
    glm::vec2              tiling_factor{1.0F};
};
auto POLOS_API create_textured_cuboid(cuboid_details const& t_details = {}, ecs::entity_handle t_parent = ecs::entity_handle{.index = 0U, .version = 0U})
    -> ecs::entity_handle;

struct light_details
{
    std::string_view name{"New Light Source"};
    glm::vec3        position{0.0F};
    glm::vec3        rotation{0.0F};
    float            scale{1.0F};
    glm::vec3        color{1.0F};
    float            ambient_factor{1.0F};
    float            specular_factor{1.0F};
};
auto POLOS_API create_light_source(light_details const& t_details = {}, ecs::entity_handle t_parent = ecs::entity_handle{.index = 0U, .version = 0U})
    -> ecs::entity_handle;

struct model_details
{
    std::string_view      name;
    glm::vec3             position{0.0F};
    glm::vec3             rotation{0.0F};
    float                 scale{1.0F};
    resource::resource_id model_id;
};
auto POLOS_API create_model(model_details const& t_details = {}, ecs::entity_handle t_parent = ecs::entity_handle{.index = 0U, .version = 0U})
    -> ecs::entity_handle;

struct camera_details
{
    std::string_view name;
    glm::vec3        position{0.0F};
    glm::vec3        rotation{0.0F};
    float            scale{1.0F};
    ecs::camera_type camera_type{ecs::camera_type::kPerspective};
    float            near_z{0.1F};
    float            far_z{1000.0F};
    float            fov{60.0F}; // perspective
    float            size{10.0F};// ortho
};
auto POLOS_API create_camera(camera_details const& t_details = {}, ecs::entity_handle t_parent = ecs::entity_handle{.index = 0U, .version = 0U})
    -> ecs::entity_handle;

struct sky_light_details
{
    glm::vec3 color{1.0F};
    float     ambient_factor{1.0F};
    float     specular_factor{1.0F};
};
auto POLOS_API create_sky_light(sky_light_details const& t_details = {}) -> ecs::entity_handle;

auto POLOS_API add_component_camera(ecs::entity_handle t_entity) -> ecs::camera_component*;
auto POLOS_API get_component_camera(ecs::entity_handle t_entity) -> ecs::camera_component*;
auto POLOS_API get_const_component_camera(ecs::entity_handle t_entity) -> ecs::camera_component const*;

auto POLOS_API add_component_mesh_renderer(ecs::entity_handle t_entity) -> ecs::mesh_renderer_component*;
auto POLOS_API get_component_mesh_renderer(ecs::entity_handle t_entity) -> ecs::mesh_renderer_component*;
auto POLOS_API get_const_component_mesh_renderer(ecs::entity_handle t_entity) -> ecs::mesh_renderer_component const*;

auto POLOS_API add_component_transform(ecs::entity_handle t_entity) -> ecs::transform_component*;
auto POLOS_API get_component_transform(ecs::entity_handle t_entity) -> ecs::transform_component*;
auto POLOS_API get_const_component_transform(ecs::entity_handle t_entity) -> ecs::transform_component const*;

auto POLOS_API get_component_info(ecs::entity_handle t_entity) -> ecs::info_component*;
auto POLOS_API get_const_component_info(ecs::entity_handle t_entity) -> ecs::info_component const*;

auto POLOS_API add_component_light(ecs::entity_handle t_entity) -> ecs::light_component*;
auto POLOS_API get_component_light(ecs::entity_handle t_entity) -> ecs::light_component*;
auto POLOS_API get_const_component_light(ecs::entity_handle t_entity) -> ecs::light_component const*;

auto POLOS_API entity_at_index(ecs::entity_index t_index) -> ecs::entity_handle;
auto POLOS_API entity_data_at_index(ecs::entity_index t_index) -> ecs::entity const*;

/// Draws tRoot and its descendants from the current scene in an active ImGui frame.
/// Pass tSelectedEntity to highlight the selection and update it on click.
auto POLOS_API debug_walk_entity_tree(ecs::entity_handle t_root, ecs::entity_handle* t_selected_entity = nullptr) -> void;
}// namespace polos::scene

#endif// POLOS_SCENE_SCENE_UTIL_HPP
