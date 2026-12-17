///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_ECS_VISIBILITY_COMPONENT_HPP
#define POLOS_ECS_VISIBILITY_COMPONENT_HPP

#include "polos/ecs/component.hpp"

namespace polos::ecs
{

struct VisibilityComponent
{
    static constexpr ComponentType kType = ComponentType::kVisibility;

    bool isVisible{true};
};

}// namespace polos::ecs

DEFINE_COMPONENT_LOG_FORMAT(::polos::ecs::VisibilityComponent, "Is Visible {}", tComponent.isVisible);

#endif// POLOS_ECS_VISIBILITY_COMPONENT_HPP
