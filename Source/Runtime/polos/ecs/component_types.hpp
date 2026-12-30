///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_ECS_COMPONENT_TYPES_HPP
#define POLOS_ECS_COMPONENT_TYPES_HPP

#include "polos/ecs/components/camera_component.hpp"
#include "polos/ecs/components/editor_camera_controller_component.hpp"
#include "polos/ecs/components/info_component.hpp"
#include "polos/ecs/components/mesh_renderer_component.hpp"
#include "polos/ecs/components/transform_component.hpp"
#include "polos/ecs/components/visibility_component.hpp"

namespace polos::ecs
{

template<component_type T>
struct component_enum_to_type;

template<>
struct component_enum_to_type<component_type::kInfo>
{
    using type = info_component;
};

template<>
struct component_enum_to_type<component_type::kVisibility>
{
    using type = visibility_component;
};

template<>
struct component_enum_to_type<component_type::kCamera>
{
    using type = camera_component;
};

template<>
struct component_enum_to_type<component_type::kTransform>
{
    using type = transform_component;
};

template<>
struct component_enum_to_type<component_type::kEditorCameraController>
{
    using type = editor_camera_controller_component;
};

template<>
struct component_enum_to_type<component_type::kMeshRenderer>
{
    using type = mesh_renderer_component;
};

}// namespace polos::ecs

#endif// POLOS_ECS_COMPONENT_TYPES_HPP
