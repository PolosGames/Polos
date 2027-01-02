///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_SSBO_LIGHT_INSTANCE_HPP
#define POLOS_RENDERING_SSBO_LIGHT_INSTANCE_HPP

#include <glm/glm.hpp>

namespace polos::rendering
{
struct alignas(16) light_instance
{
    glm::vec3 position{0.0F};
    float     ambient_factor{1.0F};
    glm::vec3 color{1.0F};
    float     specular_factor{1.0F};
};

}// namespace polos::rendering

#endif// POLOS_RENDERING_SSBO_LIGHT_INSTANCE_HPP
