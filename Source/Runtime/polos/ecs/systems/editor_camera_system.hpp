//
// Copyright (c) 2026 Kayra Urfali
// Permission is hereby granted under the MIT License - see LICENSE for details.
//

#ifndef POLOS_ECS_SYSTEMS_EDITOR_CAMERA_SYSTEM_HPP
#define POLOS_ECS_SYSTEMS_EDITOR_CAMERA_SYSTEM_HPP

#include "polos/polos_api.hpp"
#include "polos/scene/camera.hpp"

#include <glm/glm.hpp>

struct GLFWwindow;

namespace polos::scene
{
class scene;
}// namespace polos::scene

namespace polos::ecs
{
/// Controls the active camera when its editor controller is enabled.
class POLOS_API editor_camera_system
{
public:
    editor_camera_system() = default;
    ~editor_camera_system();

    editor_camera_system(editor_camera_system const&)                    = delete;
    editor_camera_system(editor_camera_system&&)                         = default;
    auto operator=(editor_camera_system const&) -> editor_camera_system& = delete;
    auto operator=(editor_camera_system&&) -> editor_camera_system&      = default;

    /// A null window allows camera updates without changing the cursor mode.
    auto update(scene::scene* t_scene, float t_delta_time, GLFWwindow* t_window = nullptr) -> void;
private:
    auto reset_() -> void;

    scene::scene*        m_scene{nullptr};
    scene::camera_handle m_camera{scene::kInvalidCameraHandle};
    GLFWwindow*          m_window{nullptr};
    glm::vec2            m_target_rotation{0.0F};
    glm::vec3            m_velocity{0.0F};
    bool                 m_was_looking{false};
};

}// namespace polos::ecs

#endif// POLOS_ECS_SYSTEMS_EDITOR_CAMERA_SYSTEM_HPP
