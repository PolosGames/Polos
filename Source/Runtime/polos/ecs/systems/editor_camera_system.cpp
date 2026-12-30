//
// Copyright (c) 2026 Kayra Urfali
// Permission is hereby granted under the MIT License - see LICENSE for details.
//

#include "polos/ecs/systems/editor_camera_system.hpp"

#include "polos/ecs/components/camera_component.hpp"
#include "polos/ecs/components/editor_camera_controller_component.hpp"
#include "polos/ecs/components/transform_component.hpp"
#include "polos/ecs/view.hpp"
#include "polos/input/input_state.hpp"
#include "polos/scene/scene.hpp"

#include <glm/gtc/quaternion.hpp>

#include <GLFW/glfw3.h>

#include <algorithm>
#include <cmath>

namespace polos::ecs
{
namespace
{
auto key_axis(std::int32_t t_positive, std::int32_t t_negative) -> float
{
    using input::is_key_down;
    return static_cast<float>(is_key_down(t_positive)) - static_cast<float>(is_key_down(t_negative));
}
}// namespace

editor_camera_system::~editor_camera_system()
{
    reset_();
}

auto editor_camera_system::update(scene::scene* t_scene, float const t_delta_time, GLFWwindow* t_window) -> void
{
    if (t_scene == nullptr)
    {
        reset_();
        return;
    }

    view<entity_handle, read<camera_component, transform_component, editor_camera_controller_component>> const cameras{t_scene};

    for (auto const& [camera, camera_component, current_transform, controller] : cameras)
    {
        if (camera != t_scene->active_camera)
        {
            continue;
        }

        if (m_scene != t_scene || m_camera != camera || m_window != t_window)
        {
            reset_();
            m_scene           = t_scene;
            m_camera          = camera;
            m_window          = t_window;
            m_target_rotation = glm::vec2{current_transform->rotation};
        }

        bool const looking = input::is_key_down(GLFW_MOUSE_BUTTON_RIGHT);
        if (looking != m_was_looking && m_window != nullptr)
        {
            glfwSetInputMode(m_window, GLFW_CURSOR, looking ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
        }

        if (looking && m_was_looking)
        {
            auto const mouse_delta = input::g_input_state.mouse_delta;
            m_target_rotation.x    = std::clamp(m_target_rotation.x - (mouse_delta.y * controller->look_sensitivity), -90.0F, 89.9F);
            m_target_rotation.y    = std::remainder(m_target_rotation.y - (mouse_delta.x * controller->look_sensitivity), 360.0F);
        }

        auto const      delta_time = std::clamp(t_delta_time, 0.0F, 0.1F);
        constexpr float kSmoothness{20.0F};
        auto const      blend    = 1.0F - std::exp(-kSmoothness * delta_time);
        glm::vec3       rotation = current_transform->rotation;
        rotation.x               = glm::mix(rotation.x, m_target_rotation.x, blend);
        rotation.y               = std::remainder(rotation.y + (std::remainder(m_target_rotation.y - rotation.y, 360.0F) * blend), 360.0F);

        glm::vec3 direction{0.0F};
        if (looking)
        {
            auto const yaw     = glm::angleAxis(glm::radians(rotation.y), glm::vec3{0.0F, 1.0F, 0.0F});
            auto const pitch   = glm::angleAxis(glm::radians(rotation.x), glm::vec3{1.0F, 0.0F, 0.0F});
            auto const forward = yaw * pitch * glm::vec3{0.0F, 0.0F, -1.0F};
            auto const right   = yaw * glm::vec3{1.0F, 0.0F, 0.0F};

            direction = forward * key_axis(GLFW_KEY_W, GLFW_KEY_S) + right * key_axis(GLFW_KEY_D, GLFW_KEY_A) +
                        glm::vec3{0.0F, 1.0F, 0.0F} * key_axis(GLFW_KEY_SPACE, GLFW_KEY_LEFT_CONTROL);
            if (glm::length(direction) > 0.0F)
            {
                direction = glm::normalize(direction);
            }
        }

        auto const target_velocity    = direction * controller->move_speed;
        m_velocity                    = glm::mix(m_velocity, target_velocity, blend);
        glm::vec3 const next_position = current_transform->position + m_velocity * delta_time;
        if (current_transform->position != next_position || current_transform->rotation != rotation)
        {
            auto* transform     = t_scene->get_mutable_component<transform_component>(camera);
            transform->position = next_position;
            transform->rotation = rotation;
        }
        m_was_looking = looking;
        return;
    }

    reset_();
}

auto editor_camera_system::reset_() -> void
{
    if (m_was_looking && m_window != nullptr)
    {
        glfwSetInputMode(m_window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    }
    m_scene           = nullptr;
    m_camera          = kInvalidEntityHandle;
    m_window          = nullptr;
    m_target_rotation = glm::vec2{0.0F};
    m_velocity        = glm::vec3{0.0F};
    m_was_looking     = false;
}

}// namespace polos::ecs
