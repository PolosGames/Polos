//
// Copyright (c) 2025 Kayra Urfali
// Permission is hereby granted under the MIT License - see LICENSE for details.
//
#include "polos/utils/assert.hpp"
#define VMA_IMPLEMENTATION

#include "polos/logging/log_macros.hpp"
#include "polos/rendering/common.hpp"
#include "polos/rendering/rendering_error_domain.hpp"
#include "polos/rendering/resources/buffer.hpp"
#include "polos/rendering/resources/image.hpp"
#include "polos/rendering/vk/queue_family_indices.hpp"
#include "polos/rendering/vk/vulkan_context.hpp"
#include "polos/rendering/vk/vulkan_device.hpp"
#include "polos/rendering/vk/vulkan_utils.hpp"
#include "polos/utils/error_code.hpp"

#include <vulkan/vulkan.h>

#include <algorithm>
#include <cassert>
#include <limits>
#include <optional>
#include <span>
#include <string_view>

namespace polos::rendering
{

namespace
{

constexpr std::uint32_t const kVendorNvidia{0x10DEU};
constexpr std::uint32_t const kVendorAmd{0x1002U};

auto find_graphics_queue_family(VkPhysicalDevice t_device, VkSurfaceKHR t_surface) -> std::uint32_t
{
    constexpr VkQueueFlags kRequired = VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT;

    std::uint32_t count{0U};
    vkGetPhysicalDeviceQueueFamilyProperties(t_device, &count, nullptr);

    std::vector<VkQueueFamilyProperties> families(count);
    vkGetPhysicalDeviceQueueFamilyProperties(t_device, &count, families.data());

    for (std::uint32_t index = 0U; index < count; ++index)
    {
        VkBool32 can_present{VK_FALSE};

        if ((families[index].queueFlags & kRequired) == kRequired &&
            vkGetPhysicalDeviceSurfaceSupportKHR(t_device, index, t_surface, &can_present) == VK_SUCCESS && can_present == VK_TRUE)
        {
            return index;
        }
    }
    return VK_QUEUE_FAMILY_IGNORED;
}

auto decode_driver_version(std::uint32_t t_vendor_id, std::uint32_t t_driver_version) -> std::string
{
    if (t_vendor_id == kVendorNvidia)
    {
        std::uint32_t const driver_version = t_driver_version;

        std::uint32_t major = (driver_version >> 22) & 0x3FF;// NOLINT 10 bits for major
        std::uint32_t minor = (driver_version >> 14) & 0xFF; // NOLINT 6 bits for minor
        std::uint32_t patch = driver_version & 0xFFFF;       // NOLINT 16 bits for patch

        return std::format("{}.{}.{}", major, minor, patch);
    }
    if (t_vendor_id == kVendorAmd)// AMD
    {
        std::uint32_t const driver_version = t_driver_version;

        // Extract version components for AMD
        std::uint32_t major = (driver_version >> 22U) & 0x3FF;// NOLINT 10 bits for major
        std::uint32_t minor = (driver_version >> 12U) & 0x3FF;// NOLINT 10 bits for minor
        std::uint32_t patch = driver_version & 0xFFF;         // NOLINT 12 bits for patch

        return std::format("{}.{}.{}", major, minor, patch);
    }
    return "Not Found";
}

auto query_device_features(VkPhysicalDevice t_device, VkPhysicalDeviceVulkan13Features& t_vulkan13, VkPhysicalDeviceVulkan12Features& t_vulkan12)
    -> VkPhysicalDeviceFeatures2
{
    t_vulkan12.pNext = nullptr;
    t_vulkan13.pNext = &t_vulkan12;

    VkPhysicalDeviceFeatures2 features{
        .sType    = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
        .pNext    = &t_vulkan13,
        .features = {},
    };
    vkGetPhysicalDeviceFeatures2(t_device, &features);
    return features;
}

auto supports_device_extensions(VkPhysicalDevice t_device, std::span<char const* const> t_required) -> bool
{
    std::uint32_t count{0U};
    if (vkEnumerateDeviceExtensionProperties(t_device, nullptr, &count, nullptr) != VK_SUCCESS)
    {
        return false;
    }
    std::vector<VkExtensionProperties> extensions(count);
    if (vkEnumerateDeviceExtensionProperties(t_device, nullptr, &count, extensions.data()) != VK_SUCCESS)
    {
        return false;
    }

    return std::ranges::all_of(t_required, [&extensions](std::string_view t_name) {
        return std::ranges::any_of(extensions, [t_name](VkExtensionProperties const& t_extension) {
            return t_name == t_extension.extensionName;
        });
    });
}

struct physical_device_selection
{
    VkPhysicalDevice           device;
    VkPhysicalDeviceProperties properties;
    std::uint32_t              graphics_queue_family;
};

auto select_physical_device(VkInstance t_instance, VkSurfaceKHR t_surface, std::span<char const* const> t_extensions)
    -> std::optional<physical_device_selection>
{
    std::uint32_t count{0U};
    if (VK_SUCCESS != vkEnumeratePhysicalDevices(t_instance, &count, nullptr) || count == 0U)
    {
        return std::nullopt;
    }

    std::vector<VkPhysicalDevice> devices(count);
    if (VK_SUCCESS != vkEnumeratePhysicalDevices(t_instance, &count, devices.data()))
    {
        return std::nullopt;
    }
    devices.resize(count);

    std::optional<physical_device_selection> fallback;
    for (auto* const device : devices)
    {
        VkPhysicalDeviceProperties properties{};
        vkGetPhysicalDeviceProperties(device, &properties);
        if (properties.apiVersion < kVulkanApiVersion)
        {
            LogInfo(
                "Skipping GPU '{}' because it reports Vulkan {}.{}.{} and Polos requires Vulkan 1.3.", properties.deviceName,
                VK_API_VERSION_MAJOR(properties.apiVersion), VK_API_VERSION_MINOR(properties.apiVersion), VK_API_VERSION_PATCH(properties.apiVersion));
            continue;
        }

        VkPhysicalDeviceVulkan12Features vulkan12{};
        vulkan12.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;

        VkPhysicalDeviceVulkan13Features vulkan13{};
        vulkan13.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;

        auto const features     = query_device_features(device, vulkan13, vulkan12).features;
        bool const has_bindless = vulkan12.descriptorIndexing && vulkan12.shaderSampledImageArrayNonUniformIndexing &&
                                  vulkan12.descriptorBindingSampledImageUpdateAfterBind && vulkan12.descriptorBindingPartiallyBound &&
                                  vulkan12.runtimeDescriptorArray;
        if (!vulkan13.synchronization2 || !vulkan13.shaderTerminateInvocation || !features.multiDrawIndirect || !features.drawIndirectFirstInstance ||
            !has_bindless)
        {
            LogInfo("Skipping GPU '{}' because it lacks required feature support.", properties.deviceName);
            continue;
        }
        if (!supports_device_extensions(device, t_extensions))
        {
            LogInfo("Skipping GPU '{}' because it lacks a required device extension.", properties.deviceName);
            continue;
        }

        // Compute dispatch, rendering and presentation all use the same graphics queue.
        auto const graphics = find_graphics_queue_family(device, t_surface);
        if (graphics == VK_QUEUE_FAMILY_IGNORED)
        {
            LogInfo("Skipping GPU '{}' because it has no graphics/compute queue with presentation support.", properties.deviceName);
            continue;
        }

        physical_device_selection const selected{
            .device                = device,
            .properties            = properties,
            .graphics_queue_family = graphics,
        };
        if (properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)
        {
            return selected;
        }
        if (!fallback)
        {
            fallback = selected;
        }
    }

    return fallback;
}

auto create_command_pool(VmaAllocator t_allocator, std::uint32_t const t_gfx_q, VkDevice t_device) -> VkCommandPool
{
    image::set_allocator(t_allocator);
    buffer::set_allocator(t_allocator);

    // --- Command Pool creation ---
    VkCommandPoolCreateInfo const pool_info{
        .sType            = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .pNext            = nullptr,
        .flags            = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
        .queueFamilyIndex = t_gfx_q,
    };

    VkCommandPool pool{VK_NULL_HANDLE};
    if (VK_SUCCESS != vkCreateCommandPool(t_device, &pool_info, nullptr, &pool))
    {
        return nullptr;
    }

    return pool;
}

}// namespace

vulkan_device* vulkan_device::s_instance{nullptr};

auto vulkan_device::get() -> vulkan_device&
{
    return *s_instance;
}

vulkan_device::vulkan_device()
{
    s_instance = this;
}

vulkan_device::~vulkan_device()
{
    s_instance = nullptr;
}

auto vulkan_device::create(creation_details const& t_info) -> result<void>
{
    m_instance = vulkan_context::get().m_instance;
    m_surface  = vulkan_context::get().surface;

    auto const selected = select_physical_device(m_instance, m_surface, t_info.enabled_extensions);
    if (!selected)
    {
        return error_type{rendering_errc::kFailedFindPhysDevice};
    }

    phys_device                 = selected->device;
    m_queue_indices.gfx_q_index = selected->graphics_queue_family;
    auto const& properties      = selected->properties;
    LogInfo(
        "Selected GPU:\n- Device Name: {}\n- Driver Version: {}\n- Vulkan API Version: {}.{}.{}", properties.deviceName,
        decode_driver_version(properties.vendorID, properties.driverVersion), VK_API_VERSION_MAJOR(properties.apiVersion),
        VK_API_VERSION_MINOR(properties.apiVersion), VK_API_VERSION_PATCH(properties.apiVersion));

    VkPhysicalDeviceVulkan12Features vulkan12_features{};
    vulkan12_features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;

    VkPhysicalDeviceVulkan13Features vulkan13_features{};
    vulkan13_features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;

    auto const device_features = query_device_features(phys_device, vulkan13_features, vulkan12_features);

    constexpr float const         kQueuePrio{1.0F};
    VkDeviceQueueCreateInfo const queue_info{
        .sType            = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
        .pNext            = nullptr,
        .flags            = 0U,
        .queueFamilyIndex = m_queue_indices.gfx_q_index,
        .queueCount       = 1U,
        .pQueuePriorities = &kQueuePrio,
    };

    VkDeviceCreateInfo const device_create_info{
        .sType                   = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .pNext                   = &device_features,
        .flags                   = 0U,
        .queueCreateInfoCount    = 1U,
        .pQueueCreateInfos       = &queue_info,
        .enabledLayerCount       = 0U,     // deprecated
        .ppEnabledLayerNames     = nullptr,// deprecated
        .enabledExtensionCount   = to_vk_size(t_info.enabled_extensions.size()),
        .ppEnabledExtensionNames = t_info.enabled_extensions.data(),
        .pEnabledFeatures        = nullptr,
    };

    CHECK_VK_SUCCESS_OR_ERR(vkCreateDevice(phys_device, &device_create_info, nullptr, &logi_device), rendering_errc::kFailedCreateDevice);

    // Create VMA allocator
    VmaAllocatorCreateInfo allocator_info{};
    allocator_info.flags            = 0U;
    allocator_info.physicalDevice   = phys_device;
    allocator_info.device           = logi_device;
    allocator_info.instance         = m_instance;
    allocator_info.vulkanApiVersion = kVulkanApiVersion;

    if (VK_SUCCESS != vmaCreateAllocator(&allocator_info, &allocator))
    {
        destroy();
        return error_type{rendering_errc::kFailedCreateDevice};
    }

    LogDebug("Created VMA allocator");

    vkGetDeviceQueue(logi_device, m_queue_indices.gfx_q_index, 0U, &gfx_queue);

    if (command_pool = create_command_pool(allocator, m_queue_indices.gfx_q_index, logi_device); VK_NULL_HANDLE == command_pool)
    {
        destroy();
        return error_type{rendering_errc::kFailedCreateCmdPool};
    }

    return {};
}

auto vulkan_device::destroy() -> void
{
    LogInfo("Destroying VkDevice...");

    if (m_surface != VK_NULL_HANDLE)
    {
        vkDestroySurfaceKHR(m_instance, m_surface, nullptr);
        m_surface = VK_NULL_HANDLE;
    }
    if (allocator != VK_NULL_HANDLE)
    {
        vmaDestroyAllocator(allocator);
        allocator = VK_NULL_HANDLE;
    }
    if (command_pool != VK_NULL_HANDLE)
    {
        vkDestroyCommandPool(logi_device, command_pool, nullptr);
        command_pool = VK_NULL_HANDLE;
    }
    if (logi_device != VK_NULL_HANDLE)
    {
        vkDestroyDevice(logi_device, nullptr);
        logi_device = VK_NULL_HANDLE;
    }
    image::set_allocator(VK_NULL_HANDLE);
    buffer::set_allocator(VK_NULL_HANDLE);
    phys_device     = VK_NULL_HANDLE;
    m_instance      = VK_NULL_HANDLE;
    m_queue_indices = {};
}

auto vulkan_device::get_logical_device() const -> VkDevice
{
    return logi_device;
}

auto vulkan_device::get_physical_device() const -> VkPhysicalDevice
{
    return phys_device;
}

auto vulkan_device::get_graphics_queue_family() const -> std::uint32_t
{
    return m_queue_indices.gfx_q_index;
}

auto vulkan_device::get_allocator() const -> VmaAllocator
{
    return allocator;
}

auto vulkan_device::check_surface_format_support(VkSurfaceFormatKHR const& t_required_format) const -> bool
{
    std::uint32_t format_count{0U};
    vkGetPhysicalDeviceSurfaceFormatsKHR(phys_device, m_surface, &format_count, nullptr);

    std::vector<VkSurfaceFormatKHR> formats(format_count);
    vkGetPhysicalDeviceSurfaceFormatsKHR(phys_device, m_surface, &format_count, formats.data());

    return std::ranges::any_of(formats, [&req_format = t_required_format](VkSurfaceFormatKHR const& t_format) {
        return t_format.format == req_format.format && t_format.colorSpace == req_format.colorSpace;
    });
}

auto vulkan_device::check_present_mode_support(VkPresentModeKHR t_required_mode) const -> bool
{
    std::uint32_t mode_count{0U};
    vkGetPhysicalDeviceSurfacePresentModesKHR(phys_device, m_surface, &mode_count, nullptr);

    std::vector<VkPresentModeKHR> modes(mode_count);
    vkGetPhysicalDeviceSurfacePresentModesKHR(phys_device, m_surface, &mode_count, modes.data());

    return std::ranges::any_of(modes, [t_required_mode](VkPresentModeKHR const t_mode) {
        return t_mode == t_required_mode;
    });
}

}// namespace polos::rendering