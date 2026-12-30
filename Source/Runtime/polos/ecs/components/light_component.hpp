///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_ECS_COMPONENTS_LIGHT_COMPONENT_HPP
#define POLOS_ECS_COMPONENTS_LIGHT_COMPONENT_HPP

#include "polos/ecs/component.hpp"

#include <glm/glm.hpp>

namespace polos::ecs
{
struct light_component
{
    static constexpr component_type kType = component_type::kLight;

    glm::vec3 color{1.0F};
    float     ambient_factor{1.0F};
    float     specular_factor{1.0F};

    bool is_sky{false};
};
}// namespace polos::ecs

DEFINE_COMPONENT_LOG_FORMAT(
    ::polos::ecs::light_component,
    "Color: ({}, {}, {}), Ambient Factor: {}, Specular Factor: {}",
    t_component.color.r,
    t_component.color.g,
    t_component.color.b,
    t_component.ambient_factor,
    t_component.specular_factor);

#endif// POLOS_ECS_COMPONENTS_LIGHT_COMPONENT_HPP
