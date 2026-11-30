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

class Buffer;

struct CameraUniform
{
    glm::mat4                 viewProj;
    std::array<glm::vec4, 6U> frustumPlanes;
};

auto CreateCameraUniformBuffer() -> std::unique_ptr<Buffer>;
}// namespace polos::rendering

#endif// POLOS_RENDERING_CAMERA_UNIFORM_HPP
