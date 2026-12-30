///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_PLATFORM_I_WINDOW_SURFACE_HPP
#define POLOS_PLATFORM_I_WINDOW_SURFACE_HPP

#include "polos/platform/framebuffer_size.hpp"

#include <vulkan/vulkan.h>

#include <vector>

namespace polos::platform
{

class i_window_surface
{
public:
    virtual ~i_window_surface() = default;

    i_window_surface(i_window_surface const&)            = delete;
    i_window_surface(i_window_surface&&)                 = delete;
    i_window_surface& operator=(i_window_surface const&) = delete;
    i_window_surface& operator=(i_window_surface&&)      = delete;

    [[nodiscard]] virtual auto required_instance_extensions() const -> std::vector<char const*> = 0;
    /// @return The created surface, or VK_NULL_HANDLE on failure.
    [[nodiscard]] virtual auto create_surface(VkInstance t_instance) const -> VkSurfaceKHR = 0;
    [[nodiscard]] virtual auto get_framebuffer_size() const -> framebuffer_size            = 0;
protected:
    i_window_surface() = default;
};

}// namespace polos::platform

#endif// POLOS_PLATFORM_I_WINDOW_SURFACE_HPP
