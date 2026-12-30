///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_PLATFORM_GLFW_WINDOW_SURFACE_HPP
#define POLOS_PLATFORM_GLFW_WINDOW_SURFACE_HPP

#include "polos/platform/i_window_surface.hpp"
#include "polos/polos_api.hpp"

struct GLFWwindow;

namespace polos::platform
{

/// Binds the renderer to glfw without the renderer knowing glfw exists.
class POLOS_API glfw_window_surface final : public i_window_surface
{
public:
    explicit glfw_window_surface(GLFWwindow* t_window);
    ~glfw_window_surface() override = default;

    [[nodiscard]] auto required_instance_extensions() const -> std::vector<char const*> override;
    [[nodiscard]] auto create_surface(VkInstance t_instance) const -> VkSurfaceKHR override;
    [[nodiscard]] auto get_framebuffer_size() const -> framebuffer_size override;
private:
    GLFWwindow* m_window{nullptr};
};

}// namespace polos::platform

#endif// POLOS_PLATFORM_GLFW_WINDOW_SURFACE_HPP
