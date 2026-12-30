///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/rendering/uniforms/camera_uniform.hpp"

#include "polos/rendering/resources/buffer.hpp"
#include "polos/utils/assert.hpp"

namespace polos::rendering
{
auto create_camera_uniform_buffer() -> std::unique_ptr<buffer>
{
    auto buffer = buffer::create(
        buffer_description{
            .size        = sizeof(camera_uniform),
            .usage       = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
            .residence   = memory_residence::kHost,
            .host_access = host_access_flags::kSeqWrite,
        });
    PL_ASSERT(nullptr != buffer, "Camera uniform buffer could not be created");

    return buffer;
}

}// namespace polos::rendering
