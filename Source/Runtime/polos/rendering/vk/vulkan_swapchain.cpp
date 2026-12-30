//
// Copyright (c) 2025 Kayra Urfali
// Permission is hereby granted under the MIT License - see LICENSE for details.
//

#include "polos/rendering/vk/vulkan_swapchain.hpp"

#include "polos/logging/log_macros.hpp"
#include "polos/rendering/common.hpp"
#include "polos/rendering/rendering_error_domain.hpp"
#include "polos/rendering/resources/image.hpp"
#include "polos/rendering/vk/vulkan_context.hpp"
#include "polos/rendering/vk/vulkan_device.hpp"
#include "polos/utils/error_code.hpp"
#include "polos/utils/profiling.hpp"

#include <vulkan/vulkan.h>

#include <algorithm>
#include <cstdint>

namespace polos::rendering
{

vulkan_swapchain* vulkan_swapchain::s_instance{nullptr};

auto vulkan_swapchain::get() -> vulkan_swapchain&
{
    return *s_instance;
}

vulkan_swapchain::vulkan_swapchain()
{
    s_instance = this;
}

vulkan_swapchain::~vulkan_swapchain()
{
    s_instance = nullptr;
}

auto vulkan_swapchain::create(creation_details const& t_details) -> result<void>
{
    m_surface   = vulkan_context::get().surface;
    m_gfx_queue = vulkan_device::get().gfx_queue;
    m_device    = vulkan_device::get().logi_device;

    setup_extent_and_viewport_(vulkan_device::get().phys_device, t_details.fremebuffer_size);

    if (!select_format_and_mode_(t_details.preferred_surface_formats, t_details.preferred_present_modes))
    {
        return error_type{rendering_errc::kNoAdequateSurface};
    }

    if (!create_swapchain_handle_(t_details.transform_flags))
    {
        LogError("Failed to create the swapchain.");
        return error_type{rendering_errc::kGenericError};
    }

    LogTrace("Swapchain object created, receiving images for it...");

    if (auto res = create_image_views_(); !res.has_value())
    {
        destroy();
        return error_type{res.error()};
    }

    LogTrace("Swapchain creation done!");

    return {};
}

auto vulkan_swapchain::setup_extent_and_viewport_(VkPhysicalDevice t_phys_device, platform::framebuffer_size const& t_frame_buffer) -> void
{
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(t_phys_device, m_surface, &m_surface_cap);

    m_extent.width = m_extent_3d.width = std::clamp(t_frame_buffer.width, m_surface_cap.minImageExtent.width, m_surface_cap.maxImageExtent.width);
    m_extent.height = m_extent_3d.height = std::clamp(t_frame_buffer.height, m_surface_cap.minImageExtent.height, m_surface_cap.maxImageExtent.height);
    m_extent_3d.depth                    = 1U;

    m_render_area.offset.x = 0;
    m_render_area.offset.y = 0;
    m_render_area.extent   = m_extent;

    m_scissor.offset.x = 0;
    m_scissor.offset.y = 0;
    m_scissor.extent   = m_extent;

    m_viewport.x        = 0.0F;
    m_viewport.y        = 0.0F;
    m_viewport.width    = static_cast<float>(m_extent.width);
    m_viewport.height   = static_cast<float>(m_extent.height);
    m_viewport.minDepth = 0.0F;
    m_viewport.maxDepth = 1.0F;

    m_img_count = m_surface_cap.minImageCount + 1U;
    if (m_surface_cap.maxImageCount > 0U && m_img_count > m_surface_cap.maxImageCount)
    {
        m_img_count = m_surface_cap.maxImageCount;
    }
}

auto vulkan_swapchain::select_format_and_mode_(std::vector<VkSurfaceFormatKHR> const& t_formats, std::vector<VkPresentModeKHR> const& t_modes) -> bool
{
    auto const format = std::ranges::find_if(t_formats, [](VkSurfaceFormatKHR const& t_format) {
        return vulkan_device::get().check_surface_format_support(t_format);
    });

    auto const mode = std::ranges::find_if(t_modes, [](VkPresentModeKHR t_mode) {
        return vulkan_device::get().check_present_mode_support(t_mode);
    });

    if (format == t_formats.end() || mode == t_modes.end())
    {
        return false;
    }
    m_surface_format = *format;
    m_present_mode   = *mode;
    return true;
}

auto vulkan_swapchain::create_swapchain_handle_(VkSurfaceTransformFlagsKHR t_transform_flags) -> bool
{
    VkSwapchainCreateInfoKHR info{
        .sType                 = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
        .pNext                 = nullptr,
        .flags                 = 0U,
        .surface               = m_surface,
        .minImageCount         = m_img_count,
        .imageFormat           = m_surface_format.format,
        .imageColorSpace       = m_surface_format.colorSpace,
        .imageExtent           = m_extent,
        .imageArrayLayers      = 1U,
        .imageUsage            = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
        .imageSharingMode      = VK_SHARING_MODE_EXCLUSIVE,
        .queueFamilyIndexCount = 0U,
        .pQueueFamilyIndices   = nullptr,
        .preTransform          = static_cast<VkSurfaceTransformFlagBitsKHR>(t_transform_flags),
        .compositeAlpha        = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
        .presentMode           = m_present_mode,
        .clipped               = VK_TRUE,
        .oldSwapchain          = VK_NULL_HANDLE,
    };

    // Enable transfer source on swap chain images if supported
    if (0U != (m_surface_cap.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_SRC_BIT))
    {
        info.imageUsage |= VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    }
    // Enable transfer destination on swap chain images if supported
    if (0U != (m_surface_cap.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT))
    {
        info.imageUsage |= VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    }

    return VK_SUCCESS == vkCreateSwapchainKHR(m_device, &info, nullptr, &m_swapchain);
}

auto vulkan_swapchain::create_image_views_() -> result<void>
{
    vkGetSwapchainImagesKHR(m_device, m_swapchain, &m_img_count, nullptr);
    m_images.resize(static_cast<std::size_t>(m_img_count));
    vkGetSwapchainImagesKHR(m_device, m_swapchain, &m_img_count, m_images.data());
    m_image_views.resize(static_cast<std::size_t>(m_img_count));
    m_image_resources.resize(static_cast<std::size_t>(m_img_count));

    LogTrace("Received {} swapchain images.", m_img_count);

    auto const img_count = static_cast<std::size_t>(m_img_count);

    for (std::size_t i = 0U; i < img_count; ++i)
    {
        auto resource = image::create(image_description{.extent = m_extent_3d, .format = m_surface_format.format}, m_images[i]);
        if (!resource)
        {
            return error_type{rendering_errc::kGenericError};
        }
        m_image_resources[i] = std::move(resource);
        VkImageViewCreateInfo const create_info{
            .sType    = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
            .pNext    = nullptr,
            .flags    = 0U,
            .image    = m_images[i],
            .viewType = VK_IMAGE_VIEW_TYPE_2D,
            .format   = m_surface_format.format,
            .components{
                .r = VK_COMPONENT_SWIZZLE_IDENTITY,
                .g = VK_COMPONENT_SWIZZLE_IDENTITY,
                .b = VK_COMPONENT_SWIZZLE_IDENTITY,
                .a = VK_COMPONENT_SWIZZLE_IDENTITY,
            },
            .subresourceRange{
                .aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT,
                .baseMipLevel   = 0U,
                .levelCount     = 1U,
                .baseArrayLayer = 0U,
                .layerCount     = 1U,
            },
        };

        CHECK_VK_SUCCESS_OR_ERR(vkCreateImageView(m_device, &create_info, nullptr, &m_image_views[i]), rendering_errc::kFailedCreateSwapchainImageViews);
    }

    LogTrace("Created {} image views.", m_image_views.size());

    return {};
}

auto vulkan_swapchain::destroy() -> void
{
    LogTrace("Destroying VulkanSwapchain and associated images...");

    std::ranges::for_each(m_image_views, [this](VkImageView& t_view) {
        vkDestroyImageView(m_device, t_view, nullptr);
    });

    m_image_resources.clear();
    if (m_swapchain != VK_NULL_HANDLE)
    {
        vkDestroySwapchainKHR(m_device, m_swapchain, nullptr);
        m_swapchain = VK_NULL_HANDLE;
    }

    m_image_views.clear();
    m_images.clear();
    m_img_count      = 0U;
    m_current_image  = 0U;
    m_device         = VK_NULL_HANDLE;
    m_gfx_queue      = VK_NULL_HANDLE;
    m_surface        = VK_NULL_HANDLE;
    m_window_surface = nullptr;
}

auto vulkan_swapchain::get_surface_format() const -> VkSurfaceFormatKHR const&
{
    return m_surface_format;
}

auto vulkan_swapchain::get_present_mode() const -> VkPresentModeKHR
{
    return m_present_mode;
}

auto vulkan_swapchain::get_extent() const -> VkExtent2D const&
{
    return m_extent;
}

[[nodiscard]] auto vulkan_swapchain::get_extent_3d() const -> VkExtent3D const&
{
    return m_extent_3d;
}

auto vulkan_swapchain::get_scissor() const -> VkRect2D const&
{
    return m_scissor;
}

auto vulkan_swapchain::get_viewport() const -> VkViewport const&
{
    return m_viewport;
}

auto vulkan_swapchain::get_render_area() const -> VkRect2D const&
{
    return m_render_area;
}

auto vulkan_swapchain::acquire_next_image(acquire_next_image_details const& t_details) -> VkResult
{
    POLOS_PROFILE_ZONE("Acquire swapchain image");
    std::uint32_t  image_index{0U};
    VkResult const res = vkAcquireNextImageKHR(m_device, m_swapchain, t_details.timeout, t_details.semaphore, t_details.fence, &image_index);

    if (res != VK_SUCCESS && res != VK_SUBOPTIMAL_KHR)
    {
        return res;
    }

    m_current_image = image_index;

    // The submit waits for acquisition at TRANSFER. Put the first image transition
    // in that scope as well, retaining the layout from the previous presentation.
    auto& image = *m_image_resources[m_current_image];
    image.set_use({
        .layout   = image.get_use().layout,
        .stages   = VK_PIPELINE_STAGE_TRANSFER_BIT,
        .accesses = 0U,
    });

    return res;
}

auto vulkan_swapchain::queue_present(VkSemaphore t_wait_semaphore) const -> VkResult
{
    POLOS_PROFILE_ZONE("Present swapchain image");
    VkPresentInfoKHR const present_info{
        .sType              = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
        .pNext              = nullptr,
        .waitSemaphoreCount = 1U,
        .pWaitSemaphores    = &t_wait_semaphore,
        .swapchainCount     = 1U,
        .pSwapchains        = &m_swapchain,
        .pImageIndices      = &m_current_image,
        .pResults           = nullptr,
    };

    return vkQueuePresentKHR(m_gfx_queue, &present_info);
}

auto vulkan_swapchain::get_current_image_resource() const -> std::shared_ptr<image>
{
    return m_image_resources[m_current_image];
}

auto vulkan_swapchain::get_current_image() const -> VkImage
{
    return get_image(m_current_image);
}

auto vulkan_swapchain::get_current_image_index() const -> std::uint32_t
{
    return m_current_image;
}

auto vulkan_swapchain::get_current_image_view() const -> VkImageView
{
    return get_image_view(m_current_image);
}

auto vulkan_swapchain::get_image(std::uint32_t t_index) const -> VkImage
{
    return m_images[static_cast<std::size_t>(t_index)];
}

auto vulkan_swapchain::get_image_view(std::uint32_t t_index) const -> VkImageView
{
    return m_image_views[static_cast<std::size_t>(t_index)];
}

auto vulkan_swapchain::get_image_count() const -> std::uint32_t
{
    return m_img_count;
}

}// namespace polos::rendering
