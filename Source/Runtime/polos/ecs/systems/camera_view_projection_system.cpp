///
/// Copyright (c) 2026 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/ecs/systems/camera_view_projection_system.hpp"

#include "polos/rendering/vk/vulkan_swapchain.hpp"
#include "polos/scene/scene.hpp"
#include "polos/utils/profiling.hpp"

#include <glm/ext/matrix_clip_space.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

#include <array>

namespace polos::ecs
{
namespace
{
auto calculate_view(scene::camera const& t_camera) -> glm::mat4
{
    glm::quat const orientation{glm::radians(t_camera.rotation)};
    auto const      inverse_rotation = glm::conjugate(orientation);
    return glm::translate(glm::mat4_cast(inverse_rotation), -t_camera.position);
}

auto calculate_projection(scene::camera const& t_camera, float const t_aspect) -> glm::mat4
{
    if (t_camera.type == scene::camera_type::kOrtho)
    {
        auto const half_height = t_camera.size * 0.5F;
        auto const half_width  = half_height * t_aspect;
        return glm::orthoRH_ZO(-half_width, half_width, -half_height, half_height, t_camera.near_z, t_camera.far_z);
    }

    return glm::perspectiveRH_ZO(glm::radians(t_camera.fov), t_aspect, t_camera.near_z, t_camera.far_z);
}

auto extract_frustum_planes(glm::mat4 const& t_view_proj) -> std::array<glm::vec4, 6U>
{
    auto const row = [&t_view_proj](glm::length_t const t_row) -> glm::vec4 {
        return glm::vec4{t_view_proj[0][t_row], t_view_proj[1][t_row], t_view_proj[2][t_row], t_view_proj[3][t_row]};
    };

    auto const r0 = row(0);
    auto const r1 = row(1);
    auto const r2 = row(2);
    auto const r3 = row(3);

    // Gribb-Hartmann extraction for Vulkan's zero-to-one clip depth. Normals point inward.
    std::array<glm::vec4, 6U> planes{
        r3 + r0,// Left
        r3 - r0,// Right
        r3 + r1,// Positive clip Y
        r3 - r1,// Negative clip Y
        r2,     // Near
        r3 - r2,// Far
    };

    for (auto& plane : planes)
    {
        auto const normal_length = glm::length(glm::vec3{plane});
        if (normal_length > 0.0F)
        {
            plane /= normal_length;
        }
    }

    return planes;
}
}// namespace

auto camera_view_projection_system::update(scene::scene* t_scene) -> void
{
    auto const& extent = rendering::vulkan_swapchain::get().get_extent();
    update(t_scene, extent.width, extent.height);
}

auto camera_view_projection_system::update(scene::scene* t_scene, std::uint32_t const t_width, std::uint32_t const t_height) -> void
{
    POLOS_PROFILE_ZONE("Update camera view projections");
    if (t_scene == nullptr)
    {
        reset_();
        return;
    }

    if (t_width == 0U || t_height == 0U)
    {
        return;
    }

    auto const  active_camera = t_scene->active_camera;
    auto const* cam           = t_scene->get_camera(active_camera);
    if (cam == nullptr)
    {
        reset_();
        return;
    }

    bool const camera_changed = m_scene != t_scene || m_camera != active_camera;
    bool const extent_changed = m_extent_width != t_width || m_extent_height != t_height;
    if (!camera_changed && !extent_changed && !t_scene->is_camera_dirty(active_camera))
    {
        return;
    }

    auto const aspect     = static_cast<float>(t_width) / static_cast<float>(t_height);
    auto       projection = calculate_projection(*cam, aspect);
    projection[1][1] *= -1.0F;

    auto const view_proj = projection * calculate_view(*cam);

    auto& render_data  = t_scene->get_render_data();
    render_data.camera = rendering::camera_uniform{
        .pos            = cam->position,
        .view_proj      = view_proj,
        .frustum_planes = extract_frustum_planes(view_proj),
    };
    ++render_data.camera_version;

    m_scene         = t_scene;
    m_camera        = active_camera;
    m_extent_width  = t_width;
    m_extent_height = t_height;
}

auto camera_view_projection_system::reset_() -> void
{
    m_scene         = nullptr;
    m_camera        = scene::kInvalidCameraHandle;
    m_extent_width  = 0U;
    m_extent_height = 0U;
}

}// namespace polos::ecs
