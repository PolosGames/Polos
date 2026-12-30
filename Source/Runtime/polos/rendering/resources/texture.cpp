///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/rendering/resources/texture.hpp"

#include "polos/logging/log_macros.hpp"
#include "polos/rendering/vk/vulkan_device.hpp"

namespace polos::rendering
{

auto texture::create(resource_id const t_name, std::unique_ptr<rendering::image> t_img, sampler_details const& t_details) -> std::unique_ptr<texture>
{
    // VkPhysicalDeviceProperties phys_dev_props{};
    // vkGetPhysicalDeviceProperties(VulkanDevice::Get().physDevice, &phys_dev_props);

    VkImageViewCreateInfo const view_info{
        .sType            = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .pNext            = nullptr,
        .flags            = 0U,
        .image            = t_img->img,
        .viewType         = VK_IMAGE_VIEW_TYPE_2D,
        .format           = t_img->format,
        .components       = {},
        .subresourceRange = t_img->subresource_range,
    };

    VkImageView view{VK_NULL_HANDLE};
    if (VK_SUCCESS != vkCreateImageView(vulkan_device::get().logi_device, &view_info, nullptr, &view))
    {
        LogError("Could not create a image view for the texture.");
        return nullptr;
    }

    VkSamplerCreateInfo const sampler_info{
        .sType                   = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .pNext                   = nullptr,
        .flags                   = 0U,
        .magFilter               = t_details.mag_filter,
        .minFilter               = t_details.min_filter,
        .mipmapMode              = t_details.mipmap,
        .addressModeU            = t_details.address_mode_u,
        .addressModeV            = t_details.address_mode_v,
        .addressModeW            = VK_SAMPLER_ADDRESS_MODE_REPEAT,
        .mipLodBias              = 0.0F,
        .anisotropyEnable        = VK_FALSE,
        .maxAnisotropy           = 1.0F,
        .compareEnable           = VK_FALSE,
        .compareOp               = VK_COMPARE_OP_ALWAYS,
        .minLod                  = 0.0F,
        .maxLod                  = static_cast<float>(t_img->subresource_range.levelCount - 1U),
        .borderColor             = VK_BORDER_COLOR_INT_OPAQUE_BLACK,
        .unnormalizedCoordinates = VK_FALSE,
    };

    VkSampler sampler{VK_NULL_HANDLE};
    if (VK_SUCCESS != vkCreateSampler(vulkan_device::get().logi_device, &sampler_info, nullptr, &sampler))
    {
        LogError("Could not create a sampler for the texture");
        vkDestroyImageView(vulkan_device::get().logi_device, view, nullptr);
        return nullptr;
    }

    return std::make_unique<texture>(texture{
        .name    = t_name,
        .details = t_details,
        .image   = std::move(t_img),
        .view    = view,
        .sampler = sampler,
    });
}

}// namespace polos::rendering
