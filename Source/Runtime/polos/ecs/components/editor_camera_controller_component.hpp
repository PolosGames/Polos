///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_ECS_EDITOR_CAMERA_CONTROLLER_COMPONENT_HPP
#define POLOS_ECS_EDITOR_CAMERA_CONTROLLER_COMPONENT_HPP

#include "polos/ecs/component.hpp"

namespace polos::ecs
{
struct editor_camera_controller_component
{
    static constexpr component_type kType = component_type::kEditorCameraController;

    float move_speed{5.0F};
    float look_sensitivity{0.1F};
};
}// namespace polos::ecs

DEFINE_COMPONENT_LOG_FORMAT(
    ::polos::ecs::editor_camera_controller_component,
    "Move Speed: {}, Look Sensitivity: {}",
    t_component.move_speed,
    t_component.look_sensitivity);

#endif// POLOS_ECS_EDITOR_CAMERA_CONTROLLER_COMPONENT_HPP
