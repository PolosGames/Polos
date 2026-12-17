///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_ECS_TRANSFORM_COMPONENT_HPP
#define POLOS_ECS_TRANSFORM_COMPONENT_HPP

#include "polos/ecs/component.hpp"
#include "polos/polos_api.hpp"

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

namespace polos::ecs
{
struct POLOS_API TransformComponent
{
    static constexpr ComponentType kType = ComponentType::kTransform;

    glm::vec3 position{0.0F, 0.0F, 0.0F};
    glm::vec3 rotation{0.0F, 0.0F, 0.0F};
    float     scale{1.0F};

    void Translate(glm::vec3 const& tTranslation);
    void Rotate(glm::vec3 const& tRotation);

    [[nodiscard]] auto GetLocalTransform() const -> glm::mat4;
};

}// namespace polos::ecs

DEFINE_COMPONENT_LOG_FORMAT(
    ::polos::ecs::TransformComponent,
    "Position: ({}, {}, {}), Rotation: ({}, {}, {}), Scale: {}",
    tComponent.position.x,
    tComponent.position.y,
    tComponent.position.z,
    tComponent.rotation.x,
    tComponent.rotation.y,
    tComponent.rotation.z,
    tComponent.scale);

#endif// POLOS_ECS_TRANSFORM_COMPONENT_HPP
