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
struct info_component
{
    static constexpr component_type kType = component_type::kInfo;

    utils::string_id          debug_name{0U};
    scene::scene_graph_handle graph_handle{0U};
    std::uint32_t             child_count{0U};
    bool                      is_tree_open{false};
};
}// namespace polos::ecs

DEFINE_COMPONENT_LOG_FORMAT(
    ::polos::ecs::info_component,
    "Debug Name: \"{}\" (ID: {}), Graph Handle: {}, Child Count: {}, Is Tree Open: {}",
    ::polos::utils::get_string_from_id(t_component.debug_name),
    t_component.debug_name,
    t_component.graph_handle,
    t_component.child_count,
    t_component.is_tree_open);

#endif// POLOS_ECS_INFO_COMPONENT_HPP
