///
/// Copyright (c) 2026 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_ECS_CAMERA_VIEW_PROJECTION_SYSTEM_HPP
#define POLOS_ECS_CAMERA_VIEW_PROJECTION_SYSTEM_HPP

#include "polos/polos_api.hpp"
#include "polos/scene/camera.hpp"

#include <glm/glm.hpp>

#include <cstdint>

namespace polos::scene
{
class scene;
}// namespace polos::scene

namespace polos::ecs
{
class POLOS_API camera_view_projection_system
{
public:
    auto update(scene::scene* t_scene) -> void;
    auto update(scene::scene* t_scene, std::uint32_t t_width, std::uint32_t t_height) -> void;
private:
    auto reset_() -> void;

    scene::scene*        m_scene{nullptr};
    scene::camera_handle m_camera{scene::kInvalidCameraHandle};
    std::uint32_t        m_extent_width{0U};
    std::uint32_t        m_extent_height{0U};
};
}// namespace polos::ecs

#endif// POLOS_ECS_CAMERA_VIEW_PROJECTION_SYSTEM_HPP
