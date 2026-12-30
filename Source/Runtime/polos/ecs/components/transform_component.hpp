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
struct POLOS_API transform_component
{
    static constexpr component_type kType = component_type::kTransform;

    glm::vec3 position{0.0F, 0.0F, 0.0F};
    glm::vec3 rotation{0.0F, 0.0F, 0.0F};
    float     scale{1.0F};

    void translate(glm::vec3 const& t_translation);
    void rotate(glm::vec3 const& t_rotation);

    [[nodiscard]] auto get_local_transform() const -> glm::mat4;
};

}// namespace polos::ecs

DEFINE_COMPONENT_LOG_FORMAT(
    ::polos::ecs::transform_component,
    "Position: ({}, {}, {}), Rotation: ({}, {}, {}), Scale: {}",
    t_component.position.x,
    t_component.position.y,
    t_component.position.z,
    t_component.rotation.x,
    t_component.rotation.y,
    t_component.rotation.z,
    t_component.scale);

#endif// POLOS_ECS_TRANSFORM_COMPONENT_HPP
