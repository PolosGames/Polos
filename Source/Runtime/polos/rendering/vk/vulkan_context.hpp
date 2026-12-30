///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_VULKAN_CONTEXT_HPP
#define POLOS_RENDERING_VULKAN_CONTEXT_HPP

#include "polos/polos_api.hpp"
#include "polos/utils/error_code.hpp"

#include <vulkan/vulkan.h>

#include <vector>

namespace polos::platform
{
class i_window_surface;
}// namespace polos::platform

namespace polos::rendering
{

class vulkan_context
{
public:
    [[nodiscard]] static auto POLOS_API get() -> vulkan_context&;

    struct creation_details
    {
        platform::i_window_surface* window_surface;
    };

    vulkan_context();
    ~vulkan_context();

    vulkan_context(vulkan_context const&)            = delete;
    vulkan_context(vulkan_context&&)                 = delete;
    vulkan_context& operator=(vulkan_context const&) = delete;
    vulkan_context& operator=(vulkan_context&&)      = delete;

    [[nodiscard]] auto create(creation_details const& t_details) -> result<void>;
    auto               destroy() -> void;
    [[nodiscard]] auto has_validation_layers() const -> bool;

    VkInstance   m_instance{VK_NULL_HANDLE};
    VkSurfaceKHR surface{VK_NULL_HANDLE};
private:
    static vulkan_context* s_instance;

    auto enable_validation_layers_() -> void;

    VkDebugUtilsMessengerEXT m_dbg_messenger{VK_NULL_HANDLE};

    std::vector<char const*> m_layers;
    std::vector<char const*> m_extensions;
};

}// namespace polos::rendering

#endif// POLOS_RENDERING_VULKAN_CONTEXT_HPP
