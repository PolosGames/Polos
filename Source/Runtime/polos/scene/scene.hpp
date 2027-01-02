
// Copyright (c) 2025 Kayra Urfali
// Permission is hereby granted under the MIT License - see LICENSE for details.
//

#ifndef POLOS_SCENE_SCENE_HPP
#define POLOS_SCENE_SCENE_HPP

#include "polos/ecs/component_pool.hpp"
#include "polos/ecs/components/mesh_renderer_component.hpp"
#include "polos/ecs/components/transform_component.hpp"
#include "polos/ecs/entity.hpp"
#include "polos/ecs/settings.hpp"
#include "polos/polos_api.hpp"
#include "polos/scene/camera.hpp"
#include "polos/scene/scene_data.hpp"
#include "polos/scene/scene_graph.hpp"
#include "polos/utils/error_code.hpp"
#include "polos/utils/string_id.hpp"

#include <glm/glm.hpp>

#include <array>
#include <cstddef>
#include <limits>
#include <memory>
#include <span>
#include <unordered_map>
#include <vector>

namespace polos::ecs
{
class light_collection_system;
class mesh_instance_sync_system;
}// namespace polos::ecs

namespace polos::scene
{

struct scene_snapshot;

class POLOS_API scene
{
public:
    explicit scene(utils::string_id t_name = "Scene"_sid);
    explicit scene(utils::string_id t_name, bool t_create_editor_camera);
    ~scene();

    scene(scene const&)            = delete;
    scene(scene&&)                 = delete;
    scene& operator=(scene const&) = delete;
    scene& operator=(scene&&)      = delete;

    /// @brief Create new entity inside entity pool
    /// @param tParent Parent of the entity to assign to, defaults to sceneRoot
    /// @param tName Initial name of entity, in string_id
    [[nodiscard]] auto new_entity(ecs::entity_handle t_parent = ecs::entity_handle{.index = 0U, .version = 0U}, utils::string_id t_name = "New Entity"_sid)
        -> ecs::entity_handle;

    /// Retires the entity and its descendants. The scene root cannot be retired.
    auto retire_entity(ecs::entity_handle t_handle) -> bool;

    [[nodiscard]] auto get_parent(ecs::entity_handle t_child) -> ecs::entity_handle;
    /// Returns the first child; iterate the others with GetNextSibling.
    [[nodiscard]] auto get_child(ecs::entity_handle t_parent) -> ecs::entity_handle;
    [[nodiscard]] auto get_next_sibling(ecs::entity_handle t_child) -> ecs::entity_handle;

    template<typename T>
    auto add_component(ecs::entity_handle const t_handle, T const& t_component) -> T*
    {
        if (!is_entity_valid_(t_handle))
        {
            LogError("Entity is not valid.");
            return nullptr;
        }

        ecs::component_type type = T::kType;
        if (has_component(t_handle, type))
        {
            LogError("Entity already has the requested component {}.", static_cast<std::uint32_t>(type));
            return nullptr;
        }

        auto* component = add_component_(t_handle.index, t_component);
        if constexpr (T::kType == ecs::component_type::kTransform || T::kType == ecs::component_type::kMeshRenderer)
        {
            if (component != nullptr)
            {
                m_render_data.mesh_instance_changes.push_back(t_handle);
            }
        }
        return component;
    }

    /// @brief Returns the component that belong to the entity in an immutable form.
    /// @note Use GetMutableComponent to change the component.
    template<typename T>
    auto get_component(ecs::entity_handle const t_handle) -> T const*
    {
        if (!is_entity_valid_(t_handle))
        {
            LogError("Entity is not valid.");
            return nullptr;
        }

        ecs::component_type type = T::kType;
        if (!has_component(t_handle, type))
        {
            LogError("Entity do not have the requested component {}.", static_cast<std::uint32_t>(type));
            return nullptr;
        }

        return get_component_<T>(t_handle.index);
    }

    /// @brief Returns the component that belong to the entity in a mutable form, and marks it dirty
    template<typename T>
    auto get_mutable_component(ecs::entity_handle const t_handle) -> T*
    {
        if (!is_entity_valid_(t_handle))
        {
            LogError("Entity is not valid.");
            return nullptr;
        }

        ecs::component_type type = T::kType;
        if (!has_component(t_handle, type))
        {
            LogError("Entity do not have the requested component {}.", static_cast<std::uint32_t>(type));
            return nullptr;
        }

        mark_dirty_(t_handle, type);
        return get_component_<T>(t_handle.index);
    }

    template<typename T>
    auto has_component(ecs::entity_handle const t_handle)
    {
        return has_component(t_handle, T::kType);
    }

    [[nodiscard]] auto get_dirty_entities() const -> std::span<ecs::dirty_entity const>;
    [[nodiscard]] auto get_dirty_mask(ecs::entity_handle t_handle) const -> std::bitset<ecs::kMaxComponents>;
    auto               clear_dirty_entities() -> void;

    [[nodiscard]] auto get_render_data() -> scene_render_data&;
    [[nodiscard]] auto get_render_data() const -> scene_render_data const&;

    auto has_component(ecs::entity_handle t_handle, ecs::component_type t_comp_type) -> bool;
    auto remove_component(ecs::entity_handle t_handle, ecs::component_type t_comp_type) -> bool;

    [[nodiscard]] auto get_entity_at_index(ecs::entity_index t_index) const -> ecs::entity_handle;

    /// @brief Number of allocated entity slots, including retired slots
    [[nodiscard]] auto get_entity_pool_size() const -> ecs::entity_index;

    /// @brief Returns nullptr for indices outside the allocated entity slots.
    [[nodiscard]] auto get_entity_data_by_index(ecs::entity_index t_index) const -> ecs::entity_data const*;

    [[nodiscard]] auto get_objects_by_layer() -> std::vector<uint32_t> const&;

    /// Capture on the thread that owns the scene. The snapshot can be saved on a worker.
    [[nodiscard]] auto take_snapshot() -> result<std::shared_ptr<scene_snapshot const>>;

    [[nodiscard]] auto create_camera(camera const& t_camera = {}) -> camera_handle;
    auto               retire_camera(camera_handle t_handle) -> bool;
    [[nodiscard]] auto get_camera(camera_handle t_handle) const -> camera const*;
    [[nodiscard]] auto get_mutable_camera(camera_handle t_handle) -> camera*;
    [[nodiscard]] auto is_camera_dirty(camera_handle t_handle) const -> bool;
    [[nodiscard]] auto get_camera_at_index(camera_index t_index) const -> camera_handle;
    [[nodiscard]] auto get_camera_pool_size() const -> camera_index;
    auto               set_active_camera(camera_handle t_handle) -> bool;

    utils::string_id name{0};

    camera_handle      active_camera{kInvalidCameraHandle};
    ecs::entity_handle scene_root{ecs::kInvalidEntityHandle};
private:
    struct camera_slot
    {
        camera_handle handle{kInvalidCameraHandle};
        camera        data{};
        bool          dirty{false};
    };

    friend class scene_manager;

    friend class ecs::light_collection_system;
    friend class ecs::mesh_instance_sync_system;

    auto new_entity_() -> ecs::entity_handle;
    auto is_entity_valid_(ecs::entity_handle t_handle) const -> bool;
    auto is_camera_valid_(camera_handle t_handle) const -> bool;

    auto mark_dirty_(ecs::entity_handle t_handle, ecs::component_type t_type) -> void;
    auto discard_dirty_entity_(ecs::entity_index t_index) -> void;
    auto is_entity_dirty_(ecs::entity_index t_index) -> bool;

    template<typename T>
    auto add_component_(ecs::entity_index const t_index, T const& t_component) -> T*
    {
        ecs::component_type type = T::kType;
        if (type != ecs::component_type::kInfo && t_index == 0)
        {
            LogError("Trying to add component to scene root is not allowed.");
            return nullptr;
        }

        ecs::entity&         entity = m_entities[t_index];
        ecs::component_pool& pool   = m_component_pools[static_cast<std::size_t>(type)];

        if (!pool.is_initialized())
        {
            pool.create<T>();
        }

        auto* component = pool.get<T>(t_index);
        *component      = t_component;
        ++pool.m_total_components;

        entity.component_mask.set(static_cast<std::size_t>(type));

        return component;
    }

    template<typename T>
    auto get_component_(ecs::entity_index const t_index) -> T*
    {
        return m_component_pools[static_cast<std::size_t>(T::kType)].get<T>(t_index);
    }

    std::array<ecs::entity, ecs::settings::kMaxEntities> m_entities;
    std::array<ecs::component_pool, ecs::kMaxComponents> m_component_pools;

    static constexpr auto          kNoDirtyEntry = std::numeric_limits<std::size_t>::max();
    std::vector<std::size_t>       m_dirty_index_by_entity;
    std::vector<ecs::dirty_entity> m_dirty_entities;

    std::uint32_t              m_total_entities{0U};
    std::uint32_t              m_entities_head{0U};
    std::vector<std::uint32_t> m_free_indices;

    std::array<camera_slot, ecs::settings::kMaxCameras> m_cameras;
    camera_index                                        m_cameras_head{0U};
    std::vector<camera_index>                           m_free_camera_indices;

    scene_render_data m_render_data;

    scene_graph m_scene_graph;
};

}// namespace polos::scene

#endif// POLOS_SCENE_SCENE_HPP
