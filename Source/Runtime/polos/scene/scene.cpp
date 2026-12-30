//
// Copyright (c) 2025 Kayra Urfali
// Permission is hereby granted under the MIT License - see LICENSE for details.
//

#include "polos/scene/scene.hpp"

#include "polos/ecs/components/camera_component.hpp"
#include "polos/ecs/components/editor_camera_controller_component.hpp"
#include "polos/ecs/components/info_component.hpp"
#include "polos/ecs/components/transform_component.hpp"
#include "polos/logging/log_macros.hpp"

#include <glm/gtc/quaternion.hpp>

#include <cassert>

namespace polos::scene
{

scene::scene(utils::string_id const t_name)
    : scene(t_name, true)
{}

scene::scene(utils::string_id const t_name, bool const t_create_editor_camera)
    : name(t_name)
{
    m_render_data.mesh_instances.resize(ecs::settings::kMaxEntities);

    scene_root = new_entity_();

    add_component_(
        scene_root.index, ecs::info_component{
                              .debug_name   = "SceneRoot"_sid,
                              .graph_handle = scene_graph_handle{0U},
                              .is_tree_open = true,
                          });

    if (t_create_editor_camera)
    {
        auto const camera = new_entity(scene_root, "Editor Camera"_sid);
        add_component(camera, ecs::transform_component{.position = {0.0F, 0.0F, 5.0F}});
        add_component(camera, ecs::camera_component{.near_z = 0.1F, .far_z = 10000.0F});
        add_component(camera, ecs::editor_camera_controller_component{});
        set_active_camera(camera);
    }
}

scene::~scene() = default;

auto scene::new_entity(ecs::entity_handle const t_parent, utils::string_id const t_name) -> ecs::entity_handle
{
    if (!is_entity_valid_(t_parent))
    {
        LogError("Entity is not valid.");
        return ecs::kInvalidEntityHandle;
    }

    auto*      parent_info      = get_component_<ecs::info_component>(t_parent.index);
    auto const parent_pos_graph = parent_info->graph_handle;

    auto child = new_entity_();
    if (!ecs::is_entity_valid(child))
    {
        return ecs::kInvalidEntityHandle;
    }
    auto const graph_handle = m_scene_graph.add_child(parent_pos_graph, child);
    if (graph_handle == kInvalidSceneGraphHandle)
    {
        auto& entity        = m_entities[child.index];
        entity.handle.index = ecs::kInvalidEntityIndex;
        m_free_indices.push_back(child.index);
        --m_total_entities;
        return ecs::kInvalidEntityHandle;
    }
    add_component_(
        child.index, ecs::info_component{
                         .debug_name   = t_name,
                         .graph_handle = graph_handle,
                     });

    ++parent_info->child_count;
    m_render_data.mesh_instance_changes.push_back(child);

    return child;
}

auto scene::retire_entity(ecs::entity_handle const t_handle) -> bool
{
    if (!is_entity_valid_(t_handle))
    {
        LogError("Entity is not valid.");
        return false;
    }

    if (t_handle.index == scene_root.index)
    {
        return false;
    }

    auto const graph_handle = get_component_<ecs::info_component>(t_handle.index)->graph_handle;
    auto const root         = static_cast<scene_graph::index>(graph_handle);
    auto       current      = root;
    while (true)
    {
        auto const& node   = m_scene_graph.m_nodes[current];
        auto const  handle = node.entity;
        auto&       entity = m_entities[handle.index];

        m_render_data.mesh_instance_changes.push_back(handle);
        discard_dirty_entity_(handle.index);
        entity.handle.index = ecs::kInvalidEntityIndex;
        for (std::size_t i{0}; i < ecs::kMaxComponents; ++i)
        {
            if (entity.component_mask.test(i))
            {
                --m_component_pools[i].m_total_components;
            }
        }
        entity.component_mask.reset();

        ++entity.handle.version;

        if (entity.handle.version < ecs::kInvalidEntityVersion)
        {
            m_free_indices.push_back(handle.index);
        }
        if (active_camera.index == handle.index && active_camera.version == handle.version)
        {
            active_camera = ecs::kInvalidEntityHandle;
        }
        --m_total_entities;

        if (node.left_child != scene_graph::kInvalidIndex)
        {
            current = node.left_child;
            continue;
        }
        while (current != root && m_scene_graph.m_nodes[current].right_sibling == scene_graph::kInvalidIndex)
        {
            current = m_scene_graph.m_nodes[current].parent;
        }
        if (current == root)
        {
            break;
        }
        current = m_scene_graph.m_nodes[current].right_sibling;
    }

    --get_component_<ecs::info_component>(m_scene_graph.get_parent(graph_handle).index)->child_count;
    m_scene_graph.retire_node(graph_handle);

    return true;
}

auto scene::get_parent(ecs::entity_handle const t_child) -> ecs::entity_handle
{
    return is_entity_valid_(t_child) ? m_scene_graph.get_parent(get_component_<ecs::info_component>(t_child.index)->graph_handle) : ecs::kInvalidEntityHandle;
}

auto scene::get_child(ecs::entity_handle const t_parent) -> ecs::entity_handle
{
    return is_entity_valid_(t_parent) ? m_scene_graph.get_child(get_component_<ecs::info_component>(t_parent.index)->graph_handle) : ecs::kInvalidEntityHandle;
}

auto scene::get_next_sibling(ecs::entity_handle const t_child) -> ecs::entity_handle
{
    return is_entity_valid_(t_child) ? m_scene_graph.get_next_sibling(get_component_<ecs::info_component>(t_child.index)->graph_handle)
                                     : ecs::kInvalidEntityHandle;
}

auto scene::has_component(ecs::entity_handle const t_handle, ecs::component_type t_comp_type) -> bool
{
    if (!is_entity_valid_(t_handle))
    {
        LogError("Entity is not valid.");
        return false;
    }

    return m_entities[t_handle.index].component_mask[static_cast<std::size_t>(t_comp_type)];
}

auto scene::remove_component(ecs::entity_handle const t_handle, ecs::component_type t_comp_type) -> bool
{
    if (!is_entity_valid_(t_handle))
    {
        LogError("Entity is not valid.");
        return false;
    }

    if (t_comp_type == ecs::component_type::kInfo)
    {
        return false;
    }

    if (!has_component(t_handle, t_comp_type))
    {
        LogError("Entity do not have the requested component {}.", static_cast<std::uint32_t>(t_comp_type));
        return false;
    }

    auto const component_index = static_cast<std::size_t>(t_comp_type);
    m_entities[t_handle.index].component_mask.reset(component_index);
    --m_component_pools[component_index].m_total_components;
    if (t_comp_type == ecs::component_type::kTransform || t_comp_type == ecs::component_type::kMeshRenderer)
    {
        m_render_data.mesh_instance_changes.push_back(t_handle);
    }

    auto const dirty_index = m_dirty_index_by_entity[t_handle.index];
    if (dirty_index != kNoDirtyEntry && m_dirty_entities[dirty_index].component_mask.reset(component_index).none())
    {
        discard_dirty_entity_(t_handle.index);
    }

    return true;
}

auto scene::get_dirty_entities() const -> std::span<ecs::dirty_entity const>
{
    return m_dirty_entities;
}

auto scene::get_render_data() -> scene_render_data&
{
    return m_render_data;
}

auto scene::get_render_data() const -> scene_render_data const&
{
    return m_render_data;
}


auto scene::clear_dirty_entities() -> void
{
    for (auto const& dirty : m_dirty_entities)
    {
        m_dirty_index_by_entity[dirty.handle.index] = kNoDirtyEntry;
    }
    m_dirty_entities.clear();
}

auto scene::mark_dirty_(ecs::entity_handle t_handle, ecs::component_type t_type) -> void
{
    auto& dirty_index = m_dirty_index_by_entity[t_handle.index];
    if (dirty_index == kNoDirtyEntry)
    {
        m_dirty_entities.push_back({.handle = t_handle, .component_mask = {}});
        dirty_index = m_dirty_entities.size() - 1U;
    }
    m_dirty_entities[dirty_index].component_mask.set(static_cast<std::size_t>(t_type));
}

auto scene::discard_dirty_entity_(ecs::entity_index t_index) -> void
{
    auto& dirty_index = m_dirty_index_by_entity[t_index];
    if (dirty_index == kNoDirtyEntry)
    {
        return;
    }

    m_dirty_entities[dirty_index]                                       = m_dirty_entities.back();
    m_dirty_index_by_entity[m_dirty_entities[dirty_index].handle.index] = dirty_index;
    m_dirty_entities.pop_back();
    dirty_index = kNoDirtyEntry;
}

auto scene::is_entity_dirty_(ecs::entity_index t_index) -> bool
{
    return m_dirty_index_by_entity[t_index] != kNoDirtyEntry;
}

auto scene::get_entity_at_index(ecs::entity_index const t_index) const -> ecs::entity_handle
{
    auto const* entity = get_entity_data_by_index(t_index);
    return entity != nullptr ? entity->handle : ecs::kInvalidEntityHandle;
}

auto scene::get_entity_pool_size() const -> ecs::entity_index
{
    return m_entities_head;
}

auto scene::get_entity_data_by_index(ecs::entity_index const t_index) const -> ecs::entity_data const*
{
    return t_index < m_entities_head ? &m_entities[t_index] : nullptr;
}

auto scene::get_objects_by_layer() -> std::vector<uint32_t> const&
{
    return m_scene_graph.m_object_count_by_layer;
}

auto scene::set_active_camera(ecs::entity_handle t_handle) -> bool
{
    if (!is_entity_valid_(t_handle))
    {
        LogError("Camera is not a valid entity.");
        return false;
    }

    if (!has_component(t_handle, ecs::component_type::kCamera))
    {
        LogError("Trying to set the active camera, but provided entity does not have a camera component");
        return false;
    }

    active_camera = t_handle;

    return true;
}

auto scene::new_entity_() -> ecs::entity_handle
{
    if (m_entities_head >= ecs::settings::kMaxEntities && m_free_indices.empty())
    {
        LogError("AT MAX ENTITIES! Cannot add more.");
        return ecs::kInvalidEntityHandle;
    }

    ecs::entity_index  index  = ecs::kInvalidEntityIndex;
    ecs::entity_handle handle = ecs::kInvalidEntityHandle;
    if (m_free_indices.empty())
    {
        m_dirty_index_by_entity.push_back(kNoDirtyEntry);
        index  = m_entities_head++;
        handle = ecs::entity_handle{.index = index, .version = 0U};

        m_entities[index].handle = handle;
        m_entities[index].component_mask.reset();
    }
    else
    {
        index = m_free_indices.back();
        m_free_indices.pop_back();

        handle                   = ecs::entity_handle{.index = index, .version = m_entities[index].handle.version};
        m_entities[index].handle = handle;
        m_entities[index].component_mask.reset();
    }

    ++m_total_entities;

    return handle;
}

auto scene::is_entity_valid_(ecs::entity_handle const t_handle) -> bool
{
    return ecs::is_entity_valid(t_handle) && t_handle.index < m_entities_head && m_entities[t_handle.index].handle.index == t_handle.index &&
           m_entities[t_handle.index].handle.version == t_handle.version;
}

}// namespace polos::scene
