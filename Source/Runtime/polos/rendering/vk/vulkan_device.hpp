///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_VULKAN_DEVICE_HPP
#define POLOS_RENDERING_VULKAN_DEVICE_HPP

#include "polos/polos_api.hpp"
#include "polos/rendering/vk/i_device.hpp"
#include "polos/rendering/vk/queue_family_indices.hpp"
#include "polos/utils/error_code.hpp"

#include <vk_mem_alloc.h>

#include <vulkan/vulkan.h>

#include <vector>

namespace polos::rendering
{


class vulkan_device final : public i_device
{
public:
    [[nodiscard]] static auto POLOS_API get() -> vulkan_device&;

    struct creation_details// NOLINT
    {
        std::vector<char const*> enabled_extensions;
    };

    vulkan_device();
    ~vulkan_device() override;

    vulkan_device(vulkan_device&&)            = delete;
    vulkan_device(vulkan_device&)             = delete;
    vulkan_device& operator=(vulkan_device&&) = delete;
    vulkan_device& operator=(vulkan_device&)  = delete;

    auto create(creation_details const& t_info) -> result<void>;
    auto destroy() -> void;

    [[nodiscard]] auto get_logical_device() const -> VkDevice override;
    [[nodiscard]] auto get_physical_device() const -> VkPhysicalDevice override;
    [[nodiscard]] auto get_graphics_queue_family() const -> std::uint32_t;
    [[nodiscard]] auto get_allocator() const -> VmaAllocator override;

    [[nodiscard]] auto check_surface_format_support(VkSurfaceFormatKHR const& t_required_format) const -> bool override;
    [[nodiscard]] auto check_present_mode_support(VkPresentModeKHR t_required_mode) const -> bool override;

    VkDevice         logi_device{VK_NULL_HANDLE};
    VkPhysicalDevice phys_device{VK_NULL_HANDLE};
    VmaAllocator     allocator{VK_NULL_HANDLE};
    VkCommandPool    command_pool{VK_NULL_HANDLE};
    VkQueue          gfx_queue{VK_NULL_HANDLE};
private:
    static vulkan_device* s_instance;

    VkInstance           m_instance{VK_NULL_HANDLE};
    VkSurfaceKHR         m_surface{VK_NULL_HANDLE};
    queue_family_indices m_queue_indices;
};

}// namespace polos::rendering

#endif// POLOS_RENDERING_VULKAN_DEVICE_HPP
