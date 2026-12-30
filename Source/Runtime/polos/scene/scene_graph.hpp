///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_SCENE_SCENE_GRAPH_HPP
#define POLOS_SCENE_SCENE_GRAPH_HPP

#include "polos/ecs/entity.hpp"

#include <cstdint>
#include <limits>
#include <vector>

namespace polos::scene
{
using scene_graph_handle = std::uint64_t;

inline constexpr scene_graph_handle kInvalidSceneGraphHandle = std::numeric_limits<scene_graph_handle>::max();

[[nodiscard]] inline constexpr auto pack_scene_graph_handle(std::uint32_t const t_index, std::uint32_t const t_generation) noexcept -> scene_graph_handle
{
    return (static_cast<scene_graph_handle>(t_generation) << 32U) | t_index;
}

[[nodiscard]] inline constexpr auto get_scene_graph_index(scene_graph_handle const t_handle) noexcept -> std::uint32_t
{
    return static_cast<std::uint32_t>(t_handle);
}

[[nodiscard]] inline constexpr auto get_scene_graph_generation(scene_graph_handle const t_handle) noexcept -> std::uint32_t
{
    return static_cast<std::uint32_t>(t_handle >> 32U);
}

class POLOS_API scene_graph
{
public:
    explicit scene_graph(ecs::entity_handle t_root = ecs::entity_handle{.index = 0U, .version = 0U});
    ~scene_graph() = default;

    /// @brief Prepends a child
    /// @note sibling traversal visits newest children first
    [[nodiscard]] auto add_child(scene_graph_handle t_parent, ecs::entity_handle t_entity) -> scene_graph_handle;

    [[nodiscard]] auto get_parent(scene_graph_handle t_child) const -> ecs::entity_handle;

    /// @brief Returns the first child.
    /// @note Follow GetNextSibling to visit the remaining children.
    [[nodiscard]] auto get_child(scene_graph_handle t_parent) const -> ecs::entity_handle;
    [[nodiscard]] auto get_next_sibling(scene_graph_handle t_child) const -> ecs::entity_handle;

    /// @brief Removes a subtree; Scene must retire its entities too. The root cannot be retired.
    auto retire_node(scene_graph_handle t_handle) -> std::uint32_t;

    /// @brief Removes the first child's subtree, if present.
    auto retire_child(scene_graph_handle t_parent) -> bool;

    /// @brief Removes all descendant nodes, retaining the parent. Returns the number removed.
    auto retire_all_children(scene_graph_handle t_parent) -> std::uint32_t;
private:
    friend class scene;
    friend class scene_manager;

    using index                          = std::uint32_t;
    static constexpr index kInvalidIndex = ecs::kInvalidEntityIndex;

    struct alignas(32) node
    {
        ecs::entity_handle entity;
        index              parent{kInvalidIndex};
        index              left_child{kInvalidIndex};
        index              right_sibling{kInvalidIndex};
        index              previous_sibling{kInvalidIndex};
        std::uint32_t      generation{0U};
        int32_t            layer{-1};// sceneRoot is an invalid layer
    };

    [[nodiscard]] auto is_valid_(scene_graph_handle t_handle) const -> bool;
    auto               detach_(index t_index) -> void;
    auto               retire_subtree_(index t_index) -> std::uint32_t;

    // Retired nodes reuse parent as the free-list link.
    index             m_free_head{kInvalidIndex};
    std::vector<node> m_nodes;

    std::vector<uint32_t> m_object_count_by_layer;
};
}// namespace polos::scene

#endif// POLOS_SCENE_SCENE_GRAPH_HPP
