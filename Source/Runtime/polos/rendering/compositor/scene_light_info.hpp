///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_COMPOSITOR_SCENE_LIGHT_INFO_HPP
#define POLOS_RENDERING_COMPOSITOR_SCENE_LIGHT_INFO_HPP

#include "polos/ecs/entity.hpp"
#include "polos/ecs/settings.hpp"
#include "polos/rendering/ssbo/light_instance.hpp"

#include <glm/glm.hpp>

#include <array>
#include <cstdint>

namespace polos::rendering
{
struct scene_light_info
{
    std::uint32_t                                                    sky{0U};
    std::uint8_t                                                     light_count{0U};
    std::array<rendering::light_instance, ecs::settings::kMaxLights> light_instances;
};

}// namespace polos::rendering

#endif// POLOS_RENDERING_COMPOSITOR_SCENE_LIGHT_INFO_HPP
