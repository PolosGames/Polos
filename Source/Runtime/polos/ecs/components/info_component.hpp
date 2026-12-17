///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_ECS_INFO_COMPONENT_HPP
#define POLOS_ECS_INFO_COMPONENT_HPP

#include "polos/ecs/component.hpp"
#include "polos/scene/scene_graph.hpp"
#include "polos/utils/string_map.hpp"

namespace polos::ecs
{
struct InfoComponent
{
    static constexpr ComponentType kType = ComponentType::kInfo;

    utils::string_id debugName{0U};
    scene::SceneGraphHandle graphHandle{0U};
    std::uint32_t    childCount{0U};
    bool             isTreeOpen{false};
};
}// namespace polos::ecs

DEFINE_COMPONENT_LOG_FORMAT(
    ::polos::ecs::InfoComponent,
    "Debug Name: \"{}\" (ID: {}), Graph Handle: {}, Child Count: {}, Is Tree Open: {}",
    ::polos::utils::GetStringFromID(tComponent.debugName),
    tComponent.debugName,
    tComponent.graphHandle,
    tComponent.childCount,
    tComponent.isTreeOpen);

#endif// POLOS_ECS_INFO_COMPONENT_HPP
