///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_ECS_MESH_RENDERER_COMPONENT_HPP
#define POLOS_ECS_MESH_RENDERER_COMPONENT_HPP

#include "polos/ecs/component.hpp"
#include "polos/rendering/common.hpp"
#include "polos/utils/string_map.hpp"

namespace polos::ecs
{
struct mesh_renderer_component
{
    static constexpr component_type kType = component_type::kMeshRenderer;

    rendering::resource_id mesh_id;
    rendering::resource_id material_id{rendering::kDefaultMaterial};
};
}// namespace polos::ecs

DEFINE_COMPONENT_LOG_FORMAT(
    ::polos::ecs::mesh_renderer_component,
    "Mesh: \"{}\" (ID: {}), Material: \"{}\" (ID: {})",
    ::polos::utils::get_string_from_id(t_component.mesh_id),
    t_component.mesh_id,
    ::polos::utils::get_string_from_id(t_component.material_id),
    t_component.material_id);

#endif// POLOS_ECS_MESH_RENDERER_COMPONENT_HPP
