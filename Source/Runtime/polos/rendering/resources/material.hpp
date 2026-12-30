///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_RESOURCES_MATERIAL_HPP
#define POLOS_RENDERING_RESOURCES_MATERIAL_HPP

#include "polos/polos_api.hpp"
#include "polos/rendering/common.hpp"

#include <glm/glm.hpp>

namespace polos::rendering
{
struct POLOS_API material
{
    glm::vec4   base_color_factor{1.0F};
    resource_id base_color_texture{kDefaultTexture};
    float       tiling_factor{kDefaultTilingFactor};
};
}// namespace polos::rendering

#endif// POLOS_RENDERING_RESOURCES_MATERIAL_HPP
