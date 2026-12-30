///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/platform/glfw_window_surface.hpp"

#include "polos/logging/log_macros.hpp"
#include "polos/utils/assert.hpp"

#include <GLFW/glfw3.h>

#include <iterator>

namespace polos::platform
{

glfw_window_surface::glfw_window_surface(GLFWwindow* t_window)
    : m_window{t_window}
{}

auto glfw_window_surface::required_instance_extensions() const -> std::vector<char const*>
{
    std::uint32_t count{0U};
    char const**  extensions = glfwGetRequiredInstanceExtensions(&count);

    PL_ASSERT(extensions != nullptr, "GLFW could not provide the required Vulkan instance extensions.");

    return {extensions, std::next(extensions, static_cast<std::ptrdiff_t>(count))};
}

auto glfw_window_surface::create_surface(VkInstance t_instance) const -> VkSurfaceKHR
{
    VkSurfaceKHR surface{VK_NULL_HANDLE};

    if (VK_SUCCESS != glfwCreateWindowSurface(t_instance, m_window, nullptr, &surface))
    {
        LogError("Failed to create window surface.");
        return VK_NULL_HANDLE;
    }

    return surface;
}

auto glfw_window_surface::get_framebuffer_size() const -> framebuffer_size
{
    if (glfwGetWindowAttrib(m_window, GLFW_ICONIFIED) == GLFW_TRUE)
    {
        return {.width = 0U, .height = 0U};
    }

    std::int32_t width{0};
    std::int32_t height{0};
    glfwGetFramebufferSize(m_window, &width, &height);

    return {.width = static_cast<std::uint32_t>(width), .height = static_cast<std::uint32_t>(height)};
}

}// namespace polos::platform
