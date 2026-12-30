///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/rendering/ssbo/quad_instance.hpp"

#include "polos/rendering/vk/render_context.hpp"
#include "polos/rendering/vk/vulkan_device.hpp"
#include "polos/utils/assert.hpp"

namespace polos::rendering
{

auto create_quad_instance_storage_buffer(std::size_t t_instance_count) -> std::unique_ptr<buffer>
{
    auto buffer = buffer::create(
        buffer_description{
            .size        = sizeof(quad_instance) * t_instance_count,
            .usage       = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
            .residence   = memory_residence::kHost,
            .host_access = host_access_flags::kSeqWrite,
        });

    PL_ASSERT(nullptr != buffer, "Could not create quad instance buffers");

    return buffer;
}

}// namespace polos::rendering
