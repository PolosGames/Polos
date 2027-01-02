///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_CAMERA_UNIFORM_HPP
#define POLOS_RENDERING_CAMERA_UNIFORM_HPP

#include <glm/glm.hpp>

#include <array>
#include <memory>

namespace polos::rendering
{

class buffer;

struct camera_uniform
{
    alignas(16) glm::vec3 pos{0.0F};
    alignas(16) glm::mat4 view_proj{1.0F};
    std::array<glm::vec4, 6U> frustum_planes{};
};

auto create_camera_uniform_buffer() -> std::unique_ptr<buffer>;
}// namespace polos::rendering

#endif// POLOS_RENDERING_CAMERA_UNIFORM_HPP
