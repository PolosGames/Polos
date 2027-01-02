///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_SCENE_SCENE_DATA_HPP
#define POLOS_SCENE_SCENE_DATA_HPP

#include "polos/ecs/entity.hpp"
#include "polos/rendering/push_constants/scene_light_info.hpp"
#include "polos/rendering/ssbo/light_instance.hpp"
#include "polos/rendering/ssbo/mesh_instance.hpp"
#include "polos/rendering/uniforms/camera_uniform.hpp"

#include <array>
#include <cstdint>
#include <unordered_set>
#include <vector>

namespace polos::scene
{

struct scene_render_data
{
    std::vector<rendering::mesh_instance> mesh_instances;
    std::vector<ecs::entity_handle>       mesh_instance_changes;
    std::unordered_set<ecs::entity_index> pending_mesh_uploads;

    rendering::scene_light_info                                      light_info;
    std::array<rendering::light_instance, ecs::settings::kMaxLights> light_instances;

    rendering::camera_uniform camera{};
    std::uint64_t             camera_version{0U};
};

}// namespace polos::scene

#endif// POLOS_SCENE_SCENE_DATA_HPP
