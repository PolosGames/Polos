///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/ecs/systems/mesh_instance_sync_system.hpp"

#include "polos/ecs/components/mesh_renderer_component.hpp"
#include "polos/rendering/cache/material_cache.hpp"
#include "polos/rendering/cache/mesh_cache.hpp"
#include "polos/rendering/cache/texture_cache.hpp"
#include "polos/scene/scene.hpp"
#include "polos/utils/profiling.hpp"

namespace polos::ecs
{

namespace
{
constexpr auto kTransformBit    = static_cast<std::size_t>(component_type::kTransform);
constexpr auto kMeshRendererBit = static_cast<std::size_t>(component_type::kMeshRenderer);
}// namespace

void mesh_instance_sync_system::update(scene::scene* t_scene)
{
    POLOS_PROFILE_ZONE("Sync mesh instances");
    if (t_scene == nullptr)
    {
        return;
    }

    for (auto const handle : t_scene->m_render_data.mesh_instance_changes)
    {
        if (t_scene->is_entity_valid_(handle))
        {
            update_instance_(*t_scene, handle);
        }
        else if (!is_entity_valid(t_scene->get_entity_at_index(handle.index)))
        {
            // A replacement entity has its own creation record for this slot.
            rendering::mesh_index const old_mesh_id = t_scene->m_render_data.mesh_instances[handle.index].mesh_id;
            if (old_mesh_id != rendering::kInvalidMeshId)
            {
                rendering::mesh_cache::get().decrease_mesh_use_by_index(old_mesh_id);
            }
            t_scene->m_render_data.mesh_instances[handle.index] = {};
            t_scene->m_render_data.pending_mesh_uploads.insert(handle.index);
        }
    }

    t_scene->m_render_data.mesh_instance_changes.clear();

    for (auto const& dirty : t_scene->get_dirty_entities())
    {
        if ((dirty.component_mask.test(kTransformBit) || dirty.component_mask.test(kMeshRendererBit)))
        {
            update_instance_(*t_scene, dirty.handle);
        }
    }
}

void mesh_instance_sync_system::update_instance_(scene::scene& t_scene, entity_handle t_entity)
{
    auto const&              mask = t_scene.m_entities[t_entity.index].component_mask;
    rendering::mesh_instance instance{
        .parent_id = t_scene.get_parent(t_entity).index,
    };
    if (mask.test(kTransformBit))
    {
        auto const&     transform = *t_scene.get_component_<transform_component>(t_entity.index);
        glm::quat const rotation{glm::radians(transform.rotation)};
        instance.position = transform.position;
        instance.rotation = glm::vec4(rotation.x, rotation.y, rotation.z, rotation.w);
        instance.scale    = transform.scale;
    }
    if (mask.test(kMeshRendererBit))
    {
        auto* const mesh = t_scene.get_component_<mesh_renderer_component>(t_entity.index);
        instance.mesh_id = rendering::mesh_cache::get().get_mesh_index(mesh->mesh_id);

        auto const& materials = rendering::material_cache::get();
        auto const* material  = materials.get_material(mesh->material_id);
        if (material == nullptr)
        {
            material = materials.get_material(rendering::kDefaultMaterial);
        }

        instance.tex_id        = rendering::texture_cache::get().get_texture_index(material->base_color_texture);
        instance.tiling_factor = material->tiling_factor;
    }

    rendering::mesh_index const old_mesh_id = t_scene.m_render_data.mesh_instances[t_entity.index].mesh_id;
    if (old_mesh_id != instance.mesh_id)
    {
        if (old_mesh_id != rendering::kInvalidMeshId)
        {
            rendering::mesh_cache::get().decrease_mesh_use_by_index(old_mesh_id);
        }
        if (instance.mesh_id != rendering::kInvalidMeshId)
        {
            rendering::mesh_cache::get().increase_mesh_use_by_index(instance.mesh_id);
        }
    }

    t_scene.m_render_data.mesh_instances[t_entity.index] = instance;
    t_scene.m_render_data.pending_mesh_uploads.insert(t_entity.index);
}

}// namespace polos::ecs
