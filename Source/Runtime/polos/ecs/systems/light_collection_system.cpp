///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/ecs/systems/light_collection_system.hpp"

#include "polos/ecs/components/light_component.hpp"
#include "polos/ecs/components/transform_component.hpp"
#include "polos/ecs/view.hpp"
#include "polos/logging/log_macros.hpp"
#include "polos/scene/scene.hpp"

namespace polos::ecs
{

void light_collection_system::update(scene::scene* t_scene)
{
    if (t_scene == nullptr)
    {
        return;
    }

    auto& render_data = t_scene->m_render_data;
    auto& light_info  = render_data.light_info;
    light_info        = {};

    for (auto [entity, transform, light] : view<entity_handle, read<transform_component, light_component>>{t_scene})
    {
        if (light_info.light_count == settings::kMaxLights)
        {
            continue;
        }

        if (light->is_sky)
        {
            light_info.color          = light->color;
            light_info.ambient_factor = light->ambient_factor;
        }

        render_data.light_instances[light_info.light_count++] = {
            .position        = transform->position,
            .ambient_factor  = light->ambient_factor,
            .color           = light->color,
            .specular_factor = light->specular_factor,
        };
    }
}

}// namespace polos::ecs
