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

enum class CameraType : std::uint8_t
{
    kOrtho,
    kPerspective,
};

constexpr auto CameraTypeToString(CameraType const tType) -> std::string_view
{
    switch (tType)
    {
        case CameraType::kOrtho: return "Orthographic";
        case CameraType::kPerspective: return "Perspective";
        default: return "Unknown";
    }
}

struct CameraComponent
{
    static constexpr ComponentType kType = ComponentType::kCamera;

    CameraType cameraType{CameraType::kPerspective};
    float      nearZ{0.1F};
    float      farZ{1000.0F};
    float      fov{60.0F}; // perspective
    float      size{10.0F};// ortho

    glm::mat4                 viewProj{1.0F};
    std::array<glm::vec4, 6U> frustumPlanes{};
};
}// namespace polos::ecs

DEFINE_COMPONENT_LOG_FORMAT(
    ::polos::ecs::CameraComponent,
    "Camera Type: {}, Near Z: {}, Far Z: {}, FOV: {}, Size: {}",
    ::polos::ecs::CameraTypeToString(tComponent.cameraType),
    tComponent.nearZ,
    tComponent.farZ,
    tComponent.fov,
    tComponent.size);

#endif// POLOS_ECS_CAMERA_COMPONENT_HPP
