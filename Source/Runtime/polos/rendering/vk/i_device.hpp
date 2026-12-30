///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_I_DEVICE_HPP
#define POLOS_RENDERING_I_DEVICE_HPP

#include <vk_mem_alloc.h>

#include <vulkan/vulkan.h>

namespace polos::rendering
{

class i_device
{
public:
    virtual ~i_device() = default;

    [[nodiscard]] virtual auto get_logical_device() const -> VkDevice          = 0;
    [[nodiscard]] virtual auto get_physical_device() const -> VkPhysicalDevice = 0;
    [[nodiscard]] virtual auto get_allocator() const -> VmaAllocator           = 0;

    [[nodiscard]] virtual auto check_surface_format_support(VkSurfaceFormatKHR const& t_format) const -> bool = 0;
    [[nodiscard]] virtual auto check_present_mode_support(VkPresentModeKHR t_mode) const -> bool              = 0;
};

}// namespace polos::rendering

#endif// POLOS_RENDERING_I_DEVICE_HPP
