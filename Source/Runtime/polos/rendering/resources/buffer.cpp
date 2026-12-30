///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/rendering/resources/buffer.hpp"

#include "polos/logging/log_macros.hpp"
#include "polos/rendering/vk/command_buffer.hpp"
#include "polos/rendering/vk/render_context.hpp"
#include "polos/utils/assert.hpp"

#include <algorithm>
#include <utility>

namespace polos::rendering
{

namespace
{

auto copy_buffer(VkBuffer t_source, VkBuffer t_destination, VkDeviceSize t_size, VkDeviceSize t_src_offset = 0U, VkDeviceSize t_dst_offset = 0U) -> bool
{
    auto cmd_buf = render_context::get().begin_single_time_commands();
    if (!cmd_buf)
    {
        return false;
    }

    VkBufferMemoryBarrier const source_barrier{
        .sType               = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER,
        .pNext               = nullptr,
        .srcAccessMask       = VK_ACCESS_MEMORY_WRITE_BIT,
        .dstAccessMask       = VK_ACCESS_TRANSFER_READ_BIT,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .buffer              = t_source,
        .offset              = t_src_offset,
        .size                = t_size,
    };
    cmd_buf.pipeline_barrier(VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, std::span{&source_barrier, 1U});

    VkBufferCopy const copy{
        .srcOffset = t_src_offset,
        .dstOffset = t_dst_offset,
        .size      = t_size,
    };
    cmd_buf.copy_buffer(t_source, t_destination, copy);

    VkBufferMemoryBarrier const barrier{
        .sType               = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER,
        .pNext               = nullptr,
        .srcAccessMask       = VK_ACCESS_TRANSFER_WRITE_BIT,
        .dstAccessMask       = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT | VK_ACCESS_HOST_READ_BIT,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .buffer              = t_destination,
        .offset              = t_dst_offset,
        .size                = t_size,
    };
    cmd_buf.pipeline_barrier(VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT | VK_PIPELINE_STAGE_HOST_BIT, std::span{&barrier, 1U});

    return render_context::get().end_single_time_commands(cmd_buf);
}

}// namespace

VmaAllocator buffer::s_allocator{VK_NULL_HANDLE};

buffer::buffer(buffer&& t_other)
{
    swap_(t_other);
}

buffer::~buffer()
{
    if (nullptr != mapping)
    {
        vmaUnmapMemory(s_allocator, allocation);
    }
    if (VK_NULL_HANDLE != buf)
    {
        vmaDestroyBuffer(s_allocator, buf, allocation);
    }
}

auto buffer::operator=(buffer&& t_other) -> buffer&
{
    if (this == &t_other)
    {
        return *this;
    }

    destroy_();
    swap_(t_other);

    return *this;
}

auto buffer::create(buffer_description const& t_desc) -> std::unique_ptr<buffer>
{
    auto usage = t_desc.usage;
    if (t_desc.resizable)
    {
        usage |= VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    }
    VkBufferCreateInfo const buffer_info{
        .sType                 = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .pNext                 = nullptr,
        .flags                 = 0U,
        .size                  = t_desc.size,
        .usage                 = usage,
        .sharingMode           = VK_SHARING_MODE_EXCLUSIVE,
        .queueFamilyIndexCount = 0U,
        .pQueueFamilyIndices   = nullptr,
    };

    VmaAllocationCreateInfo const alloc_info{
        .flags = static_cast<VmaAllocationCreateFlags>(t_desc.host_access),
        .usage = static_cast<VmaMemoryUsage>(t_desc.residence),
        .requiredFlags =
            (t_desc.host_access & host_access_flags::kSeqWrite) ? VkMemoryPropertyFlags{VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT} : VkMemoryPropertyFlags{0U},
        .preferredFlags = 0U,
        .memoryTypeBits = 0U,
        .pool           = VK_NULL_HANDLE,
        .pUserData      = nullptr,
        .priority       = 1.0F,
    };

    auto result = std::unique_ptr<buffer>(new buffer());

    if (VK_SUCCESS != vmaCreateBuffer(s_allocator, &buffer_info, &alloc_info, &result->buf, &result->allocation, nullptr))
    {
        LogError("Failed to create VMA buffer allocation.");
        return nullptr;
    }

    result->m_usage     = t_desc.usage;
    result->m_resizable = t_desc.resizable;
    result->size        = t_desc.size;
    result->residence   = t_desc.residence;
    result->host_access = t_desc.host_access;

    if (t_desc.persistently_mapped && t_desc.host_access != host_access_flags::kNone)
    {
        if (VK_SUCCESS != vmaMapMemory(s_allocator, result->allocation, &result->mapping))
        {
            LogError("Failed to map VMA buffer allocation.");
            return nullptr;
        }
    }

    return result;
}

auto buffer::create(buffer_description const& t_desc, std::span<std::byte const> t_initial_data) -> std::unique_ptr<buffer>
{
    if (t_initial_data.empty() || t_initial_data.size_bytes() != t_desc.size)
    {
        LogError("Initial buffer data must be nonempty and match the buffer size.");
        return nullptr;
    }

    auto destination_desc = t_desc;
    destination_desc.usage |= VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    destination_desc.persistently_mapped = false;
    auto destination                     = create(destination_desc);
    if (!destination)
    {
        return nullptr;
    }

    auto staging = create(
        buffer_description{
            .size                = t_desc.size,
            .usage               = VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
            .residence           = memory_residence::kHost,
            .host_access         = host_access_flags::kSeqWrite,
            .persistently_mapped = false,
            .resizable           = false,
        });

    if (!staging || !staging->write(t_initial_data.data(), t_initial_data.size_bytes()))
    {
        LogError("Failed to upload initial buffer data to staging memory.");
        return nullptr;
    }

    if (!copy_buffer(staging->buf, destination->buf, t_desc.size))
    {
        return nullptr;
    }

    return destination;
}

auto buffer::create_fixed_vertex_buffer(std::span<std::byte const> t_data) -> std::unique_ptr<buffer>
{
    return buffer::create(
        buffer_description{
            .size                = t_data.size_bytes(),
            .usage               = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
            .residence           = memory_residence::kDevice,
            .host_access         = host_access_flags::kNone,
            .persistently_mapped = false,
            .resizable           = false,
        },
        std::as_bytes(t_data));
}

auto buffer::create_fixed_index_buffer(std::span<std::byte const> t_data) -> std::unique_ptr<buffer>
{
    return buffer::create(
        buffer_description{
            .size                = t_data.size_bytes(),
            .usage               = VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
            .residence           = memory_residence::kDevice,
            .host_access         = host_access_flags::kNone,
            .persistently_mapped = false,
            .resizable           = false,
        },
        std::as_bytes(t_data));
}

auto buffer::resize(VkDeviceSize t_size) -> bool
{
    if (!m_resizable || t_size == 0U || buf == VK_NULL_HANDLE)
    {
        return false;
    }
    if (t_size == size)
    {
        return true;
    }

    auto replacement = create(
        buffer_description{
            .size                = t_size,
            .usage               = m_usage,
            .residence           = residence,
            .host_access         = host_access,
            .persistently_mapped = mapping != nullptr,
            .resizable           = m_resizable,
        });

    PL_ASSERT(nullptr != replacement, "Replacement buffer could not be created when resizing!");
    PL_ASSERT(copy_buffer(buf, replacement->buf, std::min(size, t_size)), "Buffer could not be copied into the replacement buffer!");

    swap_(*replacement);
    return true;
}

auto buffer::upload(std::span<std::byte const> t_data, VkDeviceSize const t_dst_offset) -> bool
{
    if (t_data.empty() || buf == VK_NULL_HANDLE || t_dst_offset > size || t_data.size_bytes() > (size - t_dst_offset))
    {
        LogError("Invalid upload range or uninitialized destination buffer.");
        return false;
    }

    auto const staging = create(
        buffer_description{
            .size                = t_data.size_bytes(),
            .usage               = VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
            .residence           = memory_residence::kHost,
            .host_access         = host_access_flags::kSeqWrite,
            .persistently_mapped = false,
            .resizable           = false,
        });

    if (!staging || !staging->write(t_data.data(), t_data.size_bytes()))
    {
        LogError("Failed to write upload data into staging buffer.");
        return false;
    }

    return copy_buffer(staging->buf, buf, t_data.size_bytes(), 0U, t_dst_offset);
}

auto buffer::set_allocator(VmaAllocator t_allocator) -> void
{
    s_allocator = t_allocator;
}

auto buffer::destroy_() -> void
{
    if (nullptr != mapping)
    {
        vmaUnmapMemory(s_allocator, allocation);
    }
    if (VK_NULL_HANDLE != buf)
    {
        LogInfo("Destroying VkBuffer while moving the resource. Is this intended?");
        vmaDestroyBuffer(s_allocator, buf, allocation);
    }

    allocation = VK_NULL_HANDLE;
    buf        = VK_NULL_HANDLE;
    size       = 0U;
    mapping    = nullptr;
}

auto buffer::swap_(buffer& t_other) -> void
{
    std::swap(allocation, t_other.allocation);
    std::swap(buf, t_other.buf);
    std::swap(residence, t_other.residence);
    std::swap(host_access, t_other.host_access);
    std::swap(size, t_other.size);
    std::swap(mapping, t_other.mapping);
    std::swap(m_usage, t_other.m_usage);
    std::swap(m_resizable, t_other.m_resizable);
}

}// namespace polos::rendering
