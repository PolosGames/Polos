//
// Copyright (c) 2025 Kayra Urfali
// Permission is hereby granted under the MIT License - see LICENSE for details.
//

#include "polos/scene/scene.hpp"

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
        auto const cam = create_camera(
            camera{
                .name       = "Editor Camera"_sid,
                .position   = {0.0F, 0.0F, 5.0F},
                .near_z     = 0.1F,
                .far_z      = 10000.0F,
                .controller = {.enabled = true},
            });
        set_active_camera(cam);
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

auto scene::get_dirty_mask(ecs::entity_handle const t_handle) const -> std::bitset<ecs::kMaxComponents>
{
    if (!is_entity_valid_(t_handle))
    {
        return {};
    }

    auto const dirty_index = m_dirty_index_by_entity[t_handle.index];
    return dirty_index != kNoDirtyEntry ? m_dirty_entities[dirty_index].component_mask : std::bitset<ecs::kMaxComponents>{};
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

    for (camera_index i{0U}; i < m_cameras_head; ++i)
    {
        m_cameras[i].dirty = false;
    }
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

auto scene::create_camera(camera const& t_camera) -> camera_handle
{
    if (m_cameras_head >= ecs::settings::kMaxCameras && m_free_camera_indices.empty())
    {
        LogError("AT MAX CAMERAS! Cannot add more.");
        return kInvalidCameraHandle;
    }

    camera_index  index  = kInvalidCameraIndex;
    camera_handle handle = kInvalidCameraHandle;
    if (m_free_camera_indices.empty())
    {
        index  = m_cameras_head++;
        handle = camera_handle{.index = index, .version = 0U};
    }
    else
    {
        index = m_free_camera_indices.back();
        m_free_camera_indices.pop_back();
        handle = camera_handle{.index = index, .version = m_cameras[index].handle.version};
    }

    m_cameras[index] = camera_slot{
        .handle = handle,
        .data   = t_camera,
        .dirty  = true,
    };

    return handle;
}

auto scene::retire_camera(camera_handle const t_handle) -> bool
{
    if (!is_camera_valid_(t_handle))
    {
        LogError("Camera is not valid.");
        return false;
    }

    auto& slot        = m_cameras[t_handle.index];
    slot.handle.index = kInvalidCameraIndex;
    ++slot.handle.version;
    slot.data  = {};
    slot.dirty = false;

    if (slot.handle.version < kInvalidCameraVersion)
    {
        m_free_camera_indices.push_back(t_handle.index);
    }

    if (active_camera == t_handle)
    {
        active_camera = kInvalidCameraHandle;
    }

    return true;
}

auto scene::get_camera(camera_handle const t_handle) const -> camera const*
{
    if (!is_camera_valid_(t_handle))
    {
        return nullptr;
    }
    return &m_cameras[t_handle.index].data;
}

auto scene::get_mutable_camera(camera_handle const t_handle) -> camera*
{
    if (!is_camera_valid_(t_handle))
    {
        return nullptr;
    }
    m_cameras[t_handle.index].dirty = true;
    return &m_cameras[t_handle.index].data;
}

auto scene::is_camera_dirty(camera_handle const t_handle) const -> bool
{
    return is_camera_valid_(t_handle) && m_cameras[t_handle.index].dirty;
}

auto scene::get_camera_at_index(camera_index const t_index) const -> camera_handle
{
    return t_index < m_cameras_head ? m_cameras[t_index].handle : kInvalidCameraHandle;
}

auto scene::get_camera_pool_size() const -> camera_index
{
    return m_cameras_head;
}

auto scene::set_active_camera(camera_handle const t_handle) -> bool
{
    if (!is_camera_valid_(t_handle))
    {
        LogError("Camera is not a valid handle.");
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

auto scene::is_entity_valid_(ecs::entity_handle const t_handle) const -> bool
{
    return ecs::is_entity_valid(t_handle) && t_handle.index < m_entities_head && m_entities[t_handle.index].handle.index == t_handle.index &&
           m_entities[t_handle.index].handle.version == t_handle.version;
}

auto scene::is_camera_valid_(camera_handle const t_handle) const -> bool
{
    return is_camera_valid(t_handle) && t_handle.index < m_cameras_head && m_cameras[t_handle.index].handle.index == t_handle.index &&
           m_cameras[t_handle.index].handle.version == t_handle.version;
}

}// namespace polos::scene
