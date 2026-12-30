///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_ECS_VISIBILITY_COMPONENT_HPP
#define POLOS_ECS_VISIBILITY_COMPONENT_HPP

#include "polos/ecs/component.hpp"

namespace polos::ecs
{

struct visibility_component
{
    static constexpr component_type kType = component_type::kVisibility;

    bool is_visible{true};
};

}// namespace polos::ecs

DEFINE_COMPONENT_LOG_FORMAT(::polos::ecs::visibility_component, "Is Visible {}", t_component.is_visible);

#endif// POLOS_ECS_VISIBILITY_COMPONENT_HPP
