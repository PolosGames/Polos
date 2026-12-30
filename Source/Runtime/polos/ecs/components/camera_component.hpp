///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_ECS_CAMERA_COMPONENT_HPP
#define POLOS_ECS_CAMERA_COMPONENT_HPP

#include "polos/ecs/component.hpp"

#include <glm/glm.hpp>

#include <array>
#include <cstdint>

namespace polos::ecs
{

enum class camera_type : std::uint8_t
{
    kOrtho,
    kPerspective,
};

constexpr auto camera_type_to_string(camera_type const t_type) -> std::string_view
{
    switch (t_type)
    {
        case camera_type::kOrtho: return "Orthographic";
        case camera_type::kPerspective: return "Perspective";
        default: return "Unknown";
    }
}

struct camera_component
{
    static constexpr component_type kType = component_type::kCamera;

    camera_type camera_type{camera_type::kPerspective};
    float       near_z{0.1F};
    float       far_z{1000.0F};
    float       fov{60.0F}; // perspective
    float       size{10.0F};// ortho

    glm::mat4                 view_proj{1.0F};
    std::array<glm::vec4, 6U> frustum_planes{};
};
}// namespace polos::ecs

DEFINE_COMPONENT_LOG_FORMAT(
    ::polos::ecs::camera_component,
    "Camera Type: {}, Near Z: {}, Far Z: {}, FOV: {}, Size: {}",
    ::polos::ecs::camera_type_to_string(t_component.camera_type),
    t_component.near_z,
    t_component.far_z,
    t_component.fov,
    t_component.size);

#endif// POLOS_ECS_CAMERA_COMPONENT_HPP
