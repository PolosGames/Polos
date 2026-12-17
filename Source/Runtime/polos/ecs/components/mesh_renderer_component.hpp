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
struct MeshRendererComponent
{
    static constexpr ComponentType kType = ComponentType::kMeshRenderer;

    rendering::ResourceId meshId;
    rendering::ResourceId materialId{rendering::kDefaultMaterial};
};
}// namespace polos::ecs

DEFINE_COMPONENT_LOG_FORMAT(
    ::polos::ecs::MeshRendererComponent,
    "Mesh: \"{}\" (ID: {}), Material: \"{}\" (ID: {})",
    ::polos::utils::GetStringFromID(tComponent.meshId),
    tComponent.meshId,
    ::polos::utils::GetStringFromID(tComponent.materialId),
    tComponent.materialId);

#endif// POLOS_ECS_MESH_RENDERER_COMPONENT_HPP
