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
auto CalculateView(scene::Scene& tScene, EntityHandle tCamera) -> glm::mat4
{
    glm::vec3 position{0.0F};
    glm::quat orientation{1.0F, 0.0F, 0.0F, 0.0F};
    for (auto entity = tCamera; entity != tScene.sceneRoot && IsEntityValid(entity); entity = tScene.GetParent(entity))
    {
        auto const&     transform = *tScene.GetComponent<TransformComponent>(entity);
        glm::quat const rotation{glm::radians(transform.rotation)};

        position    = transform.position + rotation * (transform.scale * position);
        orientation = rotation * orientation;
    }

    auto const inverseRotation = glm::conjugate(glm::normalize(orientation));
    return glm::translate(glm::mat4_cast(inverseRotation), -position);
}

auto CalculateProjection(CameraComponent const& tCamera, float const tAspect) -> glm::mat4
{
    if (tCamera.cameraType == CameraType::kOrtho)
    {
        auto const halfHeight = tCamera.size * 0.5F;
        auto const halfWidth  = halfHeight * tAspect;
        return glm::orthoRH_ZO(-halfWidth, halfWidth, -halfHeight, halfHeight, tCamera.nearZ, tCamera.farZ);
    }

    return glm::perspectiveRH_ZO(glm::radians(tCamera.fov), tAspect, tCamera.nearZ, tCamera.farZ);
}

auto ExtractFrustumPlanes(glm::mat4 const& tViewProj) -> std::array<glm::vec4, 6U>
{
    auto const row = [&tViewProj](glm::length_t const tRow) -> glm::vec4 {
        return glm::vec4{tViewProj[0][tRow], tViewProj[1][tRow], tViewProj[2][tRow], tViewProj[3][tRow]};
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
        auto const normalLength = glm::length(glm::vec3{plane});
        if (normalLength > 0.0F)
        {
            plane /= normalLength;
        }
    }

    return planes;
}
}// namespace

auto CameraViewProjectionSystem::Update(scene::Scene* tScene) -> void
{
    auto const& extent = rendering::VulkanSwapchain::Get().GetExtent();
    POLOS_PROFILE_ZONE("Update camera view projections");
    if (extent.width == 0U || extent.height == 0U)
    {
        return;
    }

    auto const aspect = static_cast<float>(extent.width) / static_cast<float>(extent.height);
    for (auto [entity, camera] : View<EntityHandle, Write<CameraComponent>>{tScene})
    {
        auto projection = CalculateProjection(*camera, aspect);
        projection[1][1] *= -1.0F;

        camera->viewProj      = projection * CalculateView(*tScene, entity);
        camera->frustumPlanes = ExtractFrustumPlanes(camera->viewProj);
    }
}

}// namespace polos::ecs
