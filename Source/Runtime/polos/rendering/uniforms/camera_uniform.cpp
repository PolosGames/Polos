///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/rendering/uniforms/camera_uniform.hpp"

#include "polos/rendering/resources/buffer.hpp"
#include "polos/utils/assert.hpp"

namespace polos::rendering
{
auto CreateCameraUniformBuffer() -> std::unique_ptr<Buffer>
{
    auto buffer = Buffer::Create(
        BufferDescription{
            .size       = sizeof(CameraUniform),
            .usage      = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
            .residence  = MemoryResidence::kHost,
            .hostAccess = HostAccessFlags::kSeqWrite,
        });
    PL_ASSERT(nullptr != buffer, "Camera uniform buffer could not be created");

    return buffer;
}

}// namespace polos::rendering
