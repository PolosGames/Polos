///
/// Copyright (c) 2026 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/ecs/systems/camera_view_projection_system.hpp"

#include "polos/ecs/components/camera_component.hpp"
#include "polos/ecs/components/transform_component.hpp"
#include "polos/ecs/view.hpp"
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
auto calculate_view(scene::scene& t_scene, entity_handle t_camera) -> glm::mat4
{
    glm::vec3 position{0.0F};
    glm::quat orientation{1.0F, 0.0F, 0.0F, 0.0F};
    for (auto entity = t_camera; entity != t_scene.scene_root && is_entity_valid(entity); entity = t_scene.get_parent(entity))
    {
        auto const&     transform = *t_scene.get_component<transform_component>(entity);
        glm::quat const rotation{glm::radians(transform.rotation)};

        position    = transform.position + rotation * (transform.scale * position);
        orientation = rotation * orientation;
    }

    auto const inverse_rotation = glm::conjugate(glm::normalize(orientation));
    return glm::translate(glm::mat4_cast(inverse_rotation), -position);
}

auto calculate_projection(camera_component const& t_camera, float const t_aspect) -> glm::mat4
{
    if (t_camera.camera_type == camera_type::kOrtho)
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
    POLOS_PROFILE_ZONE("Update camera view projections");
    if (extent.width == 0U || extent.height == 0U)
    {
        return;
    }

    auto const aspect = static_cast<float>(extent.width) / static_cast<float>(extent.height);
    for (auto [entity, camera] : view<entity_handle, write<camera_component>>{t_scene})
    {
        auto projection = calculate_projection(*camera, aspect);
        projection[1][1] *= -1.0F;

        camera->view_proj      = projection * calculate_view(*t_scene, entity);
        camera->frustum_planes = extract_frustum_planes(camera->view_proj);
    }
}

}// namespace polos::ecs
