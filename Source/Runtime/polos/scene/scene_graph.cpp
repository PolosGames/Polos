///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/scene/scene_graph.hpp"

#include <utility>

namespace polos::scene
{

scene_graph::scene_graph(ecs::entity_handle const t_root)
{
    m_nodes.reserve(ecs::settings::kMaxEntities);
    m_nodes.push_back(node{.entity = t_root});
}

auto scene_graph::add_child(scene_graph_handle const t_parent, ecs::entity_handle const t_entity) -> scene_graph_handle
{
    if (!is_valid_(t_parent) || t_entity.index >= ecs::kInvalidEntityIndex || t_entity.version >= ecs::kInvalidEntityVersion)
    {
        return kInvalidSceneGraphHandle;
    }

    index node_index{kInvalidIndex};
    if (m_free_head != kInvalidIndex)
    {
        node_index            = m_free_head;
        m_free_head           = m_nodes[node_index].parent;
        auto const generation = m_nodes[node_index].generation;
        m_nodes[node_index]   = node{.entity = t_entity, .generation = generation};
    }
    else
    {
        if (m_nodes.size() == ecs::settings::kMaxEntities)
        {
            return kInvalidSceneGraphHandle;
        }
        node_index = static_cast<index>(m_nodes.size());
        m_nodes.push_back(node{.entity = t_entity});
    }

    auto const parent  = get_scene_graph_index(t_parent);
    auto&      node    = m_nodes[node_index];
    node.parent        = parent;
    node.right_sibling = m_nodes[parent].left_child;
    if (node.right_sibling != kInvalidIndex)
    {
        m_nodes[node.right_sibling].previous_sibling = node_index;
    }
    m_nodes[parent].left_child = node_index;

    node.layer = 1 + m_nodes[parent].layer;

    if (std::cmp_equal(node.layer, m_object_count_by_layer.size()))
    {
        m_object_count_by_layer.push_back(1);
    }
    else
    {
        ++m_object_count_by_layer[static_cast<size_t>(node.layer)];
    }

    return pack_scene_graph_handle(node_index, m_nodes[node_index].generation);
}

auto scene_graph::get_parent(scene_graph_handle const t_child) const -> ecs::entity_handle
{
    if (!is_valid_(t_child))
    {
        return ecs::kInvalidEntityHandle;
    }
    auto const parent = m_nodes[get_scene_graph_index(t_child)].parent;
    return parent != kInvalidIndex ? m_nodes[parent].entity : ecs::kInvalidEntityHandle;
}

auto scene_graph::get_child(scene_graph_handle const t_parent) const -> ecs::entity_handle
{
    if (!is_valid_(t_parent))
    {
        return ecs::kInvalidEntityHandle;
    }
    auto const child = m_nodes[get_scene_graph_index(t_parent)].left_child;
    return child != kInvalidIndex ? m_nodes[child].entity : ecs::kInvalidEntityHandle;
}

auto scene_graph::get_next_sibling(scene_graph_handle const t_child) const -> ecs::entity_handle
{
    if (!is_valid_(t_child))
    {
        return ecs::kInvalidEntityHandle;
    }

    auto const sibling = m_nodes[get_scene_graph_index(t_child)].right_sibling;
    return sibling != kInvalidIndex ? m_nodes[sibling].entity : ecs::kInvalidEntityHandle;
}

auto scene_graph::retire_node(scene_graph_handle const t_handle) -> std::uint32_t
{
    return is_valid_(t_handle) && get_scene_graph_index(t_handle) != 0U ? retire_subtree_(get_scene_graph_index(t_handle)) : 0U;
}

auto scene_graph::retire_child(scene_graph_handle const t_parent) -> bool
{
    if (!is_valid_(t_parent))
    {
        return false;
    }

    auto const child = m_nodes[get_scene_graph_index(t_parent)].left_child;
    if (child == kInvalidIndex)
    {
        return false;
    }

    retire_subtree_(child);
    return true;
}

auto scene_graph::retire_all_children(scene_graph_handle const t_parent) -> std::uint32_t
{
    if (!is_valid_(t_parent))
    {
        return 0U;
    }

    std::uint32_t count{0U};
    auto const    parent = get_scene_graph_index(t_parent);

    while (m_nodes[parent].left_child != kInvalidIndex)
    {
        count += retire_subtree_(m_nodes[parent].left_child);
    }

    return count;
}

auto scene_graph::is_valid_(scene_graph_handle const t_handle) const -> bool
{
    auto const index = get_scene_graph_index(t_handle);

    return index < m_nodes.size() && m_nodes[index].entity.index != ecs::kInvalidEntityIndex &&
           m_nodes[index].generation == get_scene_graph_generation(t_handle);
}

auto scene_graph::detach_(index const t_index) -> void
{
    auto& node = m_nodes[t_index];
    if (node.previous_sibling == kInvalidIndex)
    {
        m_nodes[node.parent].left_child = node.right_sibling;
    }
    else
    {
        m_nodes[node.previous_sibling].right_sibling = node.right_sibling;
    }
    if (node.right_sibling != kInvalidIndex)
    {
        m_nodes[node.right_sibling].previous_sibling = node.previous_sibling;
    }
    node.right_sibling = kInvalidIndex;
}

auto scene_graph::retire_subtree_(index const t_index) -> std::uint32_t
{
    detach_(t_index);
    std::uint32_t count   = 0U;
    auto          current = t_index;
    while (true)
    {
        auto& node = m_nodes[current];

        if (node.left_child != kInvalidIndex)
        {
            auto const child = node.left_child;
            node.left_child  = kInvalidIndex;
            current          = child;
            continue;
        }

        auto const next = node.right_sibling != kInvalidIndex ? node.right_sibling : node.parent;
        node.entity     = ecs::kInvalidEntityHandle;
        --m_object_count_by_layer[static_cast<std::size_t>(node.layer)];

        // Exhausted generations stay retired so an old handle can never become valid again.
        if (node.generation != std::numeric_limits<std::uint32_t>::max())
        {
            ++node.generation;
            node.parent = m_free_head;
            m_free_head = current;
        }
        ++count;
        if (current == t_index)
        {
            return count;
        }
        current = next;
    }
}

}// namespace polos::scene
