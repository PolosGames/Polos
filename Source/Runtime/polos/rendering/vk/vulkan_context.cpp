//
// Copyright (c) 2025 Kayra Urfali
// Permission is hereby granted under the MIT License - see LICENSE for details.
//

#include "polos/rendering/vk/vulkan_context.hpp"

#include "polos/logging/log_macros.hpp"
#include "polos/platform/glfw_window_surface.hpp"
#include "polos/rendering/common.hpp"
#include "polos/rendering/rendering_error_domain.hpp"
#include "polos/rendering/settings.hpp"
#include "polos/rendering/vk/vulkan_utils.hpp"

#include <algorithm>
#include <cstring>
#include <string>

namespace polos::rendering
{

namespace
{

constexpr char const* kValidationLayerName = "VK_LAYER_KHRONOS_validation";

VKAPI_ATTR VkBool32 VKAPI_CALL debug_callback(
    VkDebugUtilsMessageSeverityFlagBitsEXT      t_message_severity,
    VkDebugUtilsMessageTypeFlagsEXT             t_message_type,
    VkDebugUtilsMessengerCallbackDataEXT const* t_callback_data,
    void* /*t_user_data*/)
{
    std::string const message_type_str = [&]() {
        switch (t_message_type)
        {
            case VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT: return "GENERAL";
            case VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT: return "VALIDATION";
            case VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT: return "PERFORMANCE";
            default: return "UNKNOWN";
        }
    }();

    switch (t_message_severity)
    {
        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT: LogWarn("Vulkan {}: {}", message_type_str, t_callback_data->pMessage); break;
        case VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT: LogError("Vulkan {}: {}", message_type_str, t_callback_data->pMessage); break;
        default: break;
    }

    return VK_FALSE;
}

auto create_debug_messenger_create_info() -> VkDebugUtilsMessengerCreateInfoEXT
{
    // clang-format off
    return VkDebugUtilsMessengerCreateInfoEXT{
        .sType           = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
        .pNext           = nullptr,
        .flags           = 0U,
        .messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                           VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
        .messageType     = static_cast<VkDebugUtilsMessageTypeFlagsEXT>(VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT) |
                           static_cast<VkDebugUtilsMessageTypeFlagsEXT>(VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT) |
                           static_cast<VkDebugUtilsMessageTypeFlagsEXT>(VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT),
        .pfnUserCallback = debug_callback,
        .pUserData       = nullptr,
    };
    // clang-format on
}

bool is_validation_layers_available()
{
    std::uint32_t layer_count{0U};
    vkEnumerateInstanceLayerProperties(&layer_count, nullptr);

    std::vector<VkLayerProperties> available_layers{layer_count};
    vkEnumerateInstanceLayerProperties(&layer_count, available_layers.data());

    std::ranges::for_each(available_layers, [](VkLayerProperties const& t_layer) {
        LogDebug("Available Layer: {}", t_layer.layerName);
    });

    return std::ranges::any_of(available_layers, [](VkLayerProperties const& t_layer) {
        std::span<char const> const layer_name(t_layer.layerName);
        return std::strcmp(kValidationLayerName, layer_name.data()) == 0;
    });
}

}// namespace

vulkan_context* vulkan_context::s_instance{nullptr};

auto vulkan_context::get() -> vulkan_context&
{
    return *s_instance;
}

vulkan_context::vulkan_context()
{
    s_instance = this;
}

vulkan_context::~vulkan_context()
{
    s_instance = nullptr;
}

auto vulkan_context::create(creation_details const& t_details) -> result<void>
{
    VkApplicationInfo const app{
        .sType              = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pNext              = nullptr,
        .pApplicationName   = "Polos App",
        .applicationVersion = VK_API_VERSION_1_3,
        .pEngineName        = "Polos",
        .engineVersion      = VK_MAKE_API_VERSION(0, POLOS_VERSION_MAJOR, POLOS_VERSION_MINOR, POLOS_VERSION_PATCH),
        .apiVersion         = kVulkanApiVersion,
    };

    m_layers.clear();
    m_extensions = t_details.window_surface->required_instance_extensions();

    VkDebugUtilsMessengerCreateInfoEXT debug_info{};
    if (settings::kEnableValidationLayers)
    {
        LogDebug("Creating Vulkan Instance with Debug Messenger");
        enable_validation_layers_();
        LogDebug("Enabled validation layers.");

        debug_info = create_debug_messenger_create_info();
    }
    VkInstanceCreateInfo const instance_info{
        .sType                   = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pNext                   = settings::kEnableValidationLayers ? &debug_info : nullptr,
        .flags                   = 0U,
        .pApplicationInfo        = &app,
        .enabledLayerCount       = to_vk_size(m_layers.size()),
        .ppEnabledLayerNames     = m_layers.data(),
        .enabledExtensionCount   = to_vk_size(m_extensions.size()),
        .ppEnabledExtensionNames = m_extensions.data(),// provides VK_KHR_swapchain
    };

    if (VK_SUCCESS != vkCreateInstance(&instance_info, nullptr, &m_instance))
    {
        return error_type{rendering_errc::kFailedCreateInstance};
    }

    if (settings::kEnableValidationLayers)
    {
        VkDebugUtilsMessengerCreateInfoEXT const debug_info_2 = create_debug_messenger_create_info();
        auto const                               func         = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(//NOLINT
            vkGetInstanceProcAddr(m_instance, "vkCreateDebugUtilsMessengerEXT"));
        if (nullptr != func)
        {
            func(m_instance, &debug_info_2, nullptr, &m_dbg_messenger);
        }
        else
        {
            LogWarn("vkCreateDebugUtilsMessengerEXT function was not found!");
        }
    }

    surface = t_details.window_surface->create_surface(m_instance);
    if (surface == VK_NULL_HANDLE)
    {
        return error_type{rendering_errc::kNoAdequateSurface};
    }

    return {};
}

auto vulkan_context::destroy() -> void
{
    if (m_instance == VK_NULL_HANDLE)
    {
        return;
    }

    if (m_dbg_messenger != VK_NULL_HANDLE)
    {
        auto const func = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(// NOLINT
            vkGetInstanceProcAddr(m_instance, "vkDestroyDebugUtilsMessengerEXT"));

        if (func != nullptr && m_dbg_messenger != VK_NULL_HANDLE)
        {
            func(m_instance, m_dbg_messenger, nullptr);
        }
    }
    vkDestroyInstance(m_instance, nullptr);

    m_dbg_messenger = VK_NULL_HANDLE;
    m_instance      = VK_NULL_HANDLE;
    m_layers.clear();
    m_extensions.clear();

    LogInfo("Destroyed VulkanContext and DebugMessenger");
}

auto vulkan_context::has_validation_layers() const -> bool
{
    return !m_layers.empty();
}

auto vulkan_context::enable_validation_layers_() -> void
{
    // No need for enabling debug utils extension if validation layers are not available anyways.
    if (!is_validation_layers_available())
    {
        LogWarn("Validation layers are not available at this time.");
        return;
    }

    m_extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
    m_layers.push_back("VK_LAYER_KHRONOS_validation");
}

}// namespace polos::rendering
