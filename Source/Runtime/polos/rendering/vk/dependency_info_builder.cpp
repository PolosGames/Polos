///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/rendering/vk/dependency_info_builder.hpp"

#include "polos/rendering/vk/vulkan_utils.hpp"

#include <utility>

namespace polos::rendering
{

void dependency_info::update_buffer(std::size_t const t_barrier_index, VkBuffer t_buffer)
{
    auto& buffer = m_buffer_barriers[t_barrier_index].buffer;
    if (buffer != t_buffer)
    {
        buffer = t_buffer;
    }
}

auto dependency_info::get_info() const& -> VkDependencyInfo
{
    return {
        .sType                    = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
        .pNext                    = nullptr,
        .dependencyFlags          = m_flags,
        .memoryBarrierCount       = to_vk_size(m_memory_barriers.size()),
        .pMemoryBarriers          = m_memory_barriers.data(),
        .bufferMemoryBarrierCount = to_vk_size(m_buffer_barriers.size()),
        .pBufferMemoryBarriers    = m_buffer_barriers.data(),
        .imageMemoryBarrierCount  = to_vk_size(m_image_barriers.size()),
        .pImageMemoryBarriers     = m_image_barriers.data(),
    };
}

auto dependency_info_builder::set_flags(VkDependencyFlags const t_flags) -> dependency_info_builder&
{
    m_info.m_flags = t_flags;
    return *this;
}

auto dependency_info_builder::add_memory_barrier(scope const t_source, scope const t_destination) -> dependency_info_builder&
{
    m_info.m_memory_barriers.push_back({
        .sType         = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2,
        .pNext         = nullptr,
        .srcStageMask  = t_source.stages,
        .srcAccessMask = t_source.access,
        .dstStageMask  = t_destination.stages,
        .dstAccessMask = t_destination.access,
    });
    return *this;
}

auto dependency_info_builder::add_buffer_barrier(
    VkBuffer           t_buffer,
    scope const        t_source,
    scope const        t_destination,
    VkDeviceSize const t_offset,
    VkDeviceSize const t_size) -> dependency_info_builder&
{
    m_info.m_buffer_barriers.push_back({
        .sType               = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2,
        .pNext               = nullptr,
        .srcStageMask        = t_source.stages,
        .srcAccessMask       = t_source.access,
        .dstStageMask        = t_destination.stages,
        .dstAccessMask       = t_destination.access,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .buffer              = t_buffer,
        .offset              = t_offset,
        .size                = t_size,
    });
    return *this;
}

auto dependency_info_builder::add_image_barrier(image_transition const& t_image, scope const t_source, scope const t_destination) -> dependency_info_builder&
{
    m_info.m_image_barriers.push_back({
        .sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
        .pNext               = nullptr,
        .srcStageMask        = t_source.stages,
        .srcAccessMask       = t_source.access,
        .dstStageMask        = t_destination.stages,
        .dstAccessMask       = t_destination.access,
        .oldLayout           = t_image.old_layout,
        .newLayout           = t_image.new_layout,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image               = t_image.image,
        .subresourceRange    = t_image.range,
    });
    return *this;
}

auto dependency_info_builder::finalize() const& -> dependency_info
{
    return m_info;
}

auto dependency_info_builder::finalize() && -> dependency_info
{
    return std::move(m_info);
}

}// namespace polos::rendering
