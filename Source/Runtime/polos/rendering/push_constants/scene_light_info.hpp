///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_PUSH_CONSTANTS_SCENE_LIGHT_INFO_HPP
#define POLOS_RENDERING_PUSH_CONSTANTS_SCENE_LIGHT_INFO_HPP

#include <glm/glm.hpp>

#include <cstddef>
#include <cstdint>

namespace polos::rendering
{
struct scene_light_info
{
    glm::vec3     color{1.0F};
    float         ambient_factor{1.0F};
    std::uint32_t light_count{0U};
};

}// namespace polos::rendering

#endif// POLOS_RENDERING_PUSH_CONSTANTS_SCENE_LIGHT_INFO_HPP
