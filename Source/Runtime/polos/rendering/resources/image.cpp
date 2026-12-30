///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/rendering/resources/image.hpp"

#include "polos/logging/log_macros.hpp"
#include "polos/rendering/resources/buffer.hpp"
#include "polos/rendering/vk/command_buffer.hpp"
#include "polos/rendering/vk/render_context.hpp"

#include <utility>

namespace
{

auto aspect_mask_for_format(VkFormat t_format) -> VkImageAspectFlags
{
    switch (t_format)
    {
        case VK_FORMAT_D16_UNORM:
        case VK_FORMAT_X8_D24_UNORM_PACK32:
        case VK_FORMAT_D32_SFLOAT: return VK_IMAGE_ASPECT_DEPTH_BIT;
        case VK_FORMAT_S8_UINT: return VK_IMAGE_ASPECT_STENCIL_BIT;
        case VK_FORMAT_D16_UNORM_S8_UINT:
        case VK_FORMAT_D24_UNORM_S8_UINT:
        case VK_FORMAT_D32_SFLOAT_S8_UINT: return VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT;
        default: return VK_IMAGE_ASPECT_COLOR_BIT;
    }
}

}// namespace

namespace polos::rendering
{

auto image_use::for_layout(VkImageLayout t_layout) -> image_use
{
    switch (t_layout)
    {
        case VK_IMAGE_LAYOUT_UNDEFINED:
            return {
                .layout   = t_layout,
                .stages   = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                .accesses = 0U,
            };
        case VK_IMAGE_LAYOUT_PREINITIALIZED:
            return {
                .layout   = t_layout,
                .stages   = VK_PIPELINE_STAGE_HOST_BIT,
                .accesses = VK_ACCESS_HOST_WRITE_BIT,
            };
        case VK_IMAGE_LAYOUT_PRESENT_SRC_KHR:
            return {
                .layout   = t_layout,
                .stages   = VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
                .accesses = 0U,
            };
        case VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL:
            return {
                .layout   = t_layout,
                .stages   = VK_PIPELINE_STAGE_TRANSFER_BIT,
                .accesses = VK_ACCESS_TRANSFER_WRITE_BIT,
            };
        case VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL:
            return {
                .layout   = t_layout,
                .stages   = VK_PIPELINE_STAGE_TRANSFER_BIT,
                .accesses = VK_ACCESS_TRANSFER_READ_BIT,
            };
        case VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL:
            return {
                .layout   = t_layout,
                .stages   = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
                .accesses = VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
            };
        case VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL:
            return {
                .layout   = t_layout,
                .stages   = VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
                .accesses = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
            };
        case VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL:
            return {
                .layout   = t_layout,
                .stages   = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                .accesses = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_SHADER_READ_BIT,
            };
        case VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL:
            return {
                .layout   = t_layout,
                .stages   = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                .accesses = VK_ACCESS_SHADER_READ_BIT,
            };
        default:
            return {
                .layout   = t_layout,
                .stages   = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                .accesses = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT,
            };
    }
}

VmaAllocator image::s_allocator{VK_NULL_HANDLE};

image::image(image&& t_other)
{
    swap_(t_other);
}

image::~image()
{
    destroy_();
}

auto image::operator=(image&& t_other) -> image&
{
    if (this == &t_other)
    {
        return *this;
    }

    destroy_();
    swap_(t_other);

    return *this;
}

auto image::create(image_description const& t_desc) -> std::unique_ptr<image>
{
    VkImageCreateInfo const img_info{
        .sType                 = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .pNext                 = nullptr,
        .flags                 = 0U,
        .imageType             = 1U < t_desc.extent.depth ? VK_IMAGE_TYPE_3D : VK_IMAGE_TYPE_2D,
        .format                = t_desc.format,
        .extent                = t_desc.extent,
        .mipLevels             = t_desc.mip_levels,
        .arrayLayers           = t_desc.array_layers,
        .samples               = t_desc.samples,
        .tiling                = VK_IMAGE_TILING_OPTIMAL,
        .usage                 = t_desc.usage,
        .sharingMode           = VK_SHARING_MODE_EXCLUSIVE,
        .queueFamilyIndexCount = 0U,
        .pQueueFamilyIndices   = nullptr,
        .initialLayout         = VK_IMAGE_LAYOUT_UNDEFINED,
    };

    VmaAllocationCreateInfo const alloc_info{
        .flags          = 0U,
        .usage          = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE,
        .requiredFlags  = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
        .preferredFlags = 0U,
        .memoryTypeBits = 0U,
        .pool           = VK_NULL_HANDLE,
        .pUserData      = nullptr,
        .priority       = 1.0F,
    };

    auto* created              = new image();
    created->extent            = t_desc.extent;
    created->format            = t_desc.format;
    created->subresource_range = {
        .aspectMask     = aspect_mask_for_format(t_desc.format),
        .baseMipLevel   = 0U,
        .levelCount     = t_desc.mip_levels,
        .baseArrayLayer = 0U,
        .layerCount     = t_desc.array_layers,
    };

    if (VK_SUCCESS != vmaCreateImage(s_allocator, &img_info, &alloc_info, &created->img, &created->allocation, nullptr))
    {
        LogError("Failed to create VMA image allocation.");
        delete created;
        return nullptr;
    }
    created->m_owns_image = true;

    return std::unique_ptr<image>(created);
}

auto image::create(image_description const& t_desc, VkFormat const t_format, std::span<std::uint8_t const> t_pixel_data) -> std::unique_ptr<image>
{
    if (t_desc.format != t_format)
    {
        LogDebug("Format of the pixel data does not match the Image to be created");
        return nullptr;
    }

    auto buffer = buffer::create(
        buffer_description{
            .size        = t_pixel_data.size_bytes(),
            .usage       = VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
            .residence   = memory_residence::kDevice,
            .host_access = host_access_flags::kSeqWrite,
        });

    if (nullptr == buffer)
    {
        LogDebug("Image couldn't be created from pixels because an intermediate buffer failed to create.");
        return nullptr;
    }

    if (!buffer->write(t_pixel_data.data(), t_pixel_data.size_bytes()))
    {
        LogDebug("Buffer write of pixel data into staging buffer not successful!");
        return nullptr;
    }

    auto image = create(t_desc);
    if (nullptr == image)
    {
        return nullptr;
    }

    auto cmd_buf = render_context::get().begin_single_time_commands();
    if (!cmd_buf)
    {
        return nullptr;
    }

    image->change_layout(cmd_buf, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    image->blit_from(cmd_buf, *buffer);
    image->change_layout(cmd_buf, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    // Keep both allocations alive until the submitted copy and barriers complete.
    if (!render_context::get().end_single_time_commands(cmd_buf))
    {
        return nullptr;
    }

    return image;
}

auto image::create(image_description const& t_desc, VkImage t_img, image_use t_initial_use) -> std::unique_ptr<image>
{
    if (t_img == VK_NULL_HANDLE)
    {
        LogError("Cannot create an image wrapper for a null VkImage.");
        return nullptr;
    }
    auto created               = std::unique_ptr<image>(new image());
    created->img               = t_img;
    created->extent            = t_desc.extent;
    created->format            = t_desc.format;
    created->m_current_use     = t_initial_use;
    created->subresource_range = {
        .aspectMask     = aspect_mask_for_format(t_desc.format),
        .baseMipLevel   = 0U,
        .levelCount     = t_desc.mip_levels,
        .baseArrayLayer = 0U,
        .layerCount     = t_desc.array_layers,
    };
    return created;
}

auto image::change_layout(command_buffer& t_cmd_buf, VkImageLayout t_new_layout) -> void
{
    change_layout(t_cmd_buf, image_use::for_layout(t_new_layout));
}

auto image::change_layout(command_buffer& t_cmd_buf, image_use t_new_use) -> void
{
    VkImageMemoryBarrier const barrier{
        .sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
        .pNext               = nullptr,
        .srcAccessMask       = m_current_use.accesses,
        .dstAccessMask       = t_new_use.accesses,
        .oldLayout           = m_current_use.layout,
        .newLayout           = t_new_use.layout,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image               = img,
        .subresourceRange    = subresource_range,
    };

    // Equal layouts can still require a memory dependency (e.g. two storage-image uses).
    t_cmd_buf.pipeline_barrier(m_current_use.stages, t_new_use.stages, {}, std::span{&barrier, 1U});
    m_current_use = t_new_use;
}

auto image::blit_from(command_buffer& t_cmd_buf, image& t_blit_src) -> void
{
    if (this == &t_blit_src)
    {
        LogWarn("Trying to blit into itself, returning...");
        return;
    }

    if (extent.width != t_blit_src.extent.width || extent.height != t_blit_src.extent.height || extent.depth != t_blit_src.extent.depth)
    {
        LogWarn("Trying to blit images with different sizes. Returning...");
        return;
    }

    // TODO(sorbatdev): Check VK_FORMAT_FEATURE_BLIT_SRC_BIT and VK_FORMAT_FEATURE_BLIT_DST_BIT support
    VkImageBlit2 blit_region{
        .sType = VK_STRUCTURE_TYPE_IMAGE_BLIT_2,
        .pNext = nullptr,
        .srcSubresource =
            {
                .aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
                .mipLevel       = 0U,
                .baseArrayLayer = 0U,
                .layerCount     = 1U,
            },
        .srcOffsets =
            {
                {
                    .x = 0,
                    .y = 0,
                    .z = 0,
                },
                {
                    .x = static_cast<std::int32_t>(t_blit_src.extent.width),
                    .y = static_cast<std::int32_t>(t_blit_src.extent.height),
                    .z = 1,
                },
            },
        .dstSubresource =
            {
                .aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
                .mipLevel       = 0U,
                .baseArrayLayer = 0U,
                .layerCount     = 1U,
            },
        .dstOffsets = {
            {
                .x = 0,
                .y = 0,
                .z = 0,
            },
            {
                .x = static_cast<std::int32_t>(extent.width),
                .y = static_cast<std::int32_t>(extent.height),
                .z = 1,
            },
        },
    };

    VkBlitImageInfo2 blit_info{
        .sType          = VK_STRUCTURE_TYPE_BLIT_IMAGE_INFO_2,
        .pNext          = nullptr,
        .srcImage       = t_blit_src.img,
        .srcImageLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
        .dstImage       = img,
        .dstImageLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        .regionCount    = 1,
        .pRegions       = &blit_region,
        .filter         = VK_FILTER_LINEAR,
    };

    t_cmd_buf.blit_image2(blit_info);
}

auto image::blit_from(command_buffer& t_cmd_buf, buffer& t_blit_src) -> void
{
    VkBufferImageCopy const copy_region{
        .bufferOffset      = 0U,
        .bufferRowLength   = 0U,
        .bufferImageHeight = 0U,
        .imageSubresource =
            {
                .aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
                .mipLevel       = 0U,
                .baseArrayLayer = 0U,
                .layerCount     = 1U,
            },
        .imageOffset = {.x = 0, .y = 0, .z = 0},
        .imageExtent = extent,
    };

    t_cmd_buf.copy_buffer_to_image(t_blit_src.buf, img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, copy_region);
}

auto image::set_use(image_use t_use) -> void
{
    m_current_use = t_use;
}

auto image::get_use() const -> image_use
{
    return m_current_use;
}

auto image::set_allocator(VmaAllocator t_allocator) -> void
{
    s_allocator = t_allocator;
}

auto image::destroy_() -> void
{
    if (m_owns_image && img != VK_NULL_HANDLE)
    {
        vmaDestroyImage(s_allocator, img, allocation);
    }

    allocation        = VK_NULL_HANDLE;
    img               = VK_NULL_HANDLE;
    m_owns_image      = false;
    m_current_use     = {};
    subresource_range = {};
}

auto image::swap_(image& t_other) -> void
{
    std::swap(allocation, t_other.allocation);
    std::swap(img, t_other.img);
    std::swap(extent, t_other.extent);
    std::swap(format, t_other.format);
    std::swap(m_owns_image, t_other.m_owns_image);
    std::swap(m_current_use, t_other.m_current_use);
    std::swap(subresource_range, t_other.subresource_range);
}

}// namespace polos::rendering
