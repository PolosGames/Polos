///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/rendering/vk/vulkan_utils.hpp"

#include "polos/logging/log_macros.hpp"
#include "polos/rendering/vk/vulkan_device.hpp"

namespace polos::rendering::util
{

auto create_image_view(VkImage t_image, VkFormat t_format, VkImageAspectFlags t_aspect_flags) -> VkImageView
{
    VkImageViewCreateInfo const img_view_info{
        .sType    = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .pNext    = nullptr,
        .flags    = 0U,
        .image    = t_image,
        .viewType = VK_IMAGE_VIEW_TYPE_2D,
        .format   = t_format,
        .components =
            {
                .r = VK_COMPONENT_SWIZZLE_IDENTITY,
                .g = VK_COMPONENT_SWIZZLE_IDENTITY,
                .b = VK_COMPONENT_SWIZZLE_IDENTITY,
                .a = VK_COMPONENT_SWIZZLE_IDENTITY,
            },
        .subresourceRange = {
            .aspectMask     = t_aspect_flags,
            .baseMipLevel   = 0U,
            .levelCount     = 1U,
            .baseArrayLayer = 0U,
            .layerCount     = 1U,
        },
    };

    VkImageView img_view{VK_NULL_HANDLE};
    if (VK_SUCCESS != vkCreateImageView(vulkan_device::get().logi_device, &img_view_info, nullptr, &img_view))
    {
        LogError("Could not create image view");
        return VK_NULL_HANDLE;
    }

    return img_view;
}

auto create_framebuffer(VkRenderPass t_r_pass, std::span<VkImageView> t_attachments, VkExtent2D const& t_extent) -> VkFramebuffer
{
    VkFramebufferCreateInfo const fb_info{
        .sType           = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
        .pNext           = nullptr,
        .flags           = 0U,
        .renderPass      = t_r_pass,
        .attachmentCount = to_vk_size(t_attachments.size()),
        .pAttachments    = t_attachments.data(),
        .width           = t_extent.width,
        .height          = t_extent.height,
        .layers          = 1U,
    };

    VkFramebuffer framebuffer{VK_NULL_HANDLE};
    if (VK_SUCCESS != vkCreateFramebuffer(vulkan_device::get().logi_device, &fb_info, nullptr, &framebuffer))
    {
        return VK_NULL_HANDLE;
    }

    return framebuffer;
}

}// namespace polos::rendering::util
