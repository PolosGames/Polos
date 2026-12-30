//
// Copyright (c) 2025 Kayra Urfali
// Permission is hereby granted under the MIT License - see LICENSE for details.
//

#include "polos/rendering/vk/render_context.hpp"

#include "polos/communication/event_bus.hpp"
#include "polos/gui/backend.hpp"
#include "polos/logging/log_macros.hpp"
#include "polos/platform/events/window_framebuffer_resize.hpp"
#include "polos/rendering/cache/material_cache.hpp"
#include "polos/rendering/cache/mesh_cache.hpp"
#include "polos/rendering/cache/model_cache.hpp"
#include "polos/rendering/cache/texture_cache.hpp"
#include "polos/rendering/common.hpp"
#include "polos/rendering/compositor/render_compositor.hpp"
#include "polos/rendering/rendering_error_domain.hpp"
#include "polos/rendering/resources/buffer.hpp"
#include "polos/rendering/vk/vulkan_context.hpp"
#include "polos/rendering/vk/vulkan_device.hpp"
#include "polos/rendering/vk/vulkan_profiling.hpp"
#include "polos/rendering/vk/vulkan_swapchain.hpp"
#include "polos/utils/assert.hpp"
#include "polos/utils/error_code.hpp"

#include <vulkan/vulkan.h>

#include <array>
#include <cstdint>
#include <vector>

namespace polos::rendering
{

namespace
{
constexpr std::uint64_t kFrameWaitNanoseconds{16'000'000U};
}// namespace

render_context* render_context::s_render_context{nullptr};

auto render_context::get() -> render_context&
{
    return *s_render_context;
}

render_context::render_context()
{
    using platform::window_framebuffer_resize;
    s_render_context = this;
    communication::subscribe<window_framebuffer_resize>([this](window_framebuffer_resize&) {
        m_needs_swapchain_rebuild = true;
    });
};

render_context::~render_context()
{
    std::ignore      = shutdown();
    s_render_context = nullptr;
}

auto render_context::initialize(platform::i_window_surface& t_surface) -> result<void>
{
    if (m_is_initialized)
    {
        return {};
    }

    m_window_surface    = &t_surface;
    m_context           = std::make_unique<vulkan_context>();
    m_device            = std::make_unique<vulkan_device>();
    m_swapchain         = std::make_unique<vulkan_swapchain>();
    m_texture_cache     = std::make_unique<texture_cache>();
    m_render_compositor = std::make_unique<render_compositor>();
    m_mesh_cache        = std::make_unique<mesh_cache>();
    m_material_cache    = std::make_unique<material_cache>();
    m_model_cache       = std::make_unique<model_cache>();

    // Supporting resources share the lifecycle order of the subsystems that use them.
    m_subsystems = {
        register_subsystem(
            *m_context,
            [this] {
                return vulkan_context::creation_details{
                    .window_surface = m_window_surface,
                };
            }),
        register_subsystem(
            *m_device,
            [] {
                return vulkan_device::creation_details{
                    .enabled_extensions = {VK_KHR_SWAPCHAIN_EXTENSION_NAME},
                };
            }),
        subsystem_entry{
            .create_func =
                [this] {
                    return create_swapchain_(m_window_surface->get_framebuffer_size());
                },
            .destroy_func =
                [this] {
                    destroy_swapchain_();
                },
        },
        register_subsystem(
            *m_texture_cache,
            [] {
                return texture_cache::creation_details{};
            }),
        register_subsystem(
            *m_material_cache,
            [] {
                return material_cache::creation_details{};
            }),
        register_subsystem(
            *m_mesh_cache,
            [] {
                return mesh_cache::creation_details{};
            }),
        register_subsystem(
            *m_model_cache,
            [] {
                return model_cache::creation_details{};
            }),
        subsystem_entry{
            .create_func =
                [this] {
                    return create_frame_resources_();
                },
            .destroy_func =
                [this] {
                    destroy_frame_resources_();
                },
        },
        register_subsystem(*m_render_compositor, [] {
            return render_compositor::creation_details{};
        }),
    };

    if (auto result = create_subsystems(m_subsystems, m_initialized_subsystems); !result)
    {
        std::ignore = shutdown();
        return result;
    }

#if defined(ENABLE_PROFILING)
    std::uint32_t queue_count{0U};
    vkGetPhysicalDeviceQueueFamilyProperties(m_device->phys_device, &queue_count, nullptr);

    std::vector<VkQueueFamilyProperties> queues(queue_count);
    vkGetPhysicalDeviceQueueFamilyProperties(m_device->phys_device, &queue_count, queues.data());

    if (queues[m_device->get_graphics_queue_family()].timestampValidBits > 0U)
    {
        char const* context_name = "Vulkan graphics queue";
        m_gpu_profile_context =
            TracyVkContext(m_device->phys_device, m_device->logi_device, m_device->gfx_queue, m_frame_data.front().current_cmd_buf.get_handle());
        TracyVkContextName(m_gpu_profile_context, context_name, std::strlen(context_name));
    }
    else
    {
        LogWarn("The Vulkan graphics queue does not support GPU timestamps. Tracy will record CPU zones.");
    }
#endif

    m_is_initialized = true;
    return {};
}

auto render_context::create_swapchain_(platform::framebuffer_size const& t_fb_size) -> result<void>
{
    if (t_fb_size.width == 0U || t_fb_size.height == 0U)
    {
        LogError("Cannot create a swapchain for an empty framebuffer.");
        return error_type{rendering_errc::kNoAdequateSurface};
    }

    auto const result = m_swapchain->create({
        .fremebuffer_size = t_fb_size,
        .preferred_surface_formats =
            {
                {.format = VK_FORMAT_R8G8B8A8_SRGB, .colorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR},
                {.format = VK_FORMAT_B8G8R8A8_SRGB, .colorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR},
            },
        .preferred_present_modes =
            {
#if defined(ENABLE_PROFILING)
                VK_PRESENT_MODE_IMMEDIATE_KHR,
                VK_PRESENT_MODE_MAILBOX_KHR,
#endif
                VK_PRESENT_MODE_FIFO_KHR,
            },
        .transform_flags = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR,
    });
    if (!result)
    {
        return result;
    }

    m_submit_semaphores.resize(m_swapchain->get_image_count());
    VkSemaphoreCreateInfo const semaphore_info{
        .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0U,
    };
    for (auto& semaphore : m_submit_semaphores)
    {
        CHECK_VK_SUCCESS_OR_ERR(vkCreateSemaphore(m_device->logi_device, &semaphore_info, nullptr, &semaphore), rendering_errc::kFailedCreateSemaphore);
    }

    return {};
}

auto render_context::destroy_swapchain_() -> void
{
    m_swapchain->destroy();
    for (VkSemaphore semaphore : m_submit_semaphores)
    {
        vkDestroySemaphore(m_device->logi_device, semaphore, nullptr);
    }
    m_submit_semaphores.clear();
}

auto render_context::create_frame_resources_() -> result<void>
{
    // --- Command buffer allocations ---
    VkCommandBufferAllocateInfo const alloc_info{
        .sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .pNext              = nullptr,
        .commandPool        = m_device->command_pool,
        .level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = settings::kMaxFramesInFlight,
    };

    std::array<VkCommandBuffer, settings::kMaxFramesInFlight> handles{};
    CHECK_VK_SUCCESS_OR_ERR(vkAllocateCommandBuffers(m_device->logi_device, &alloc_info, handles.data()), rendering_errc::kFailedCmdBufAlloc);

    for (std::size_t i{0U}; i < handles.size(); ++i)
    {
        m_frame_data[i].current_cmd_buf = command_buffer{handles[i]};
    }

    // --- Synchronization objects creation ---
    VkSemaphoreCreateInfo const semaphore_info{
        .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0U,
    };
    VkFenceCreateInfo const fence_info{
        .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
        .pNext = nullptr,
        .flags = VK_FENCE_CREATE_SIGNALED_BIT,
    };

    for (std::size_t i{0U}; i < settings::kMaxFramesInFlight; ++i)
    {
        CHECK_VK_SUCCESS_OR_ERR(
            vkCreateSemaphore(m_device->logi_device, &semaphore_info, nullptr, &m_acq_semaphores[i]), rendering_errc::kFailedCreateSemaphore);
        CHECK_VK_SUCCESS_OR_ERR(vkCreateFence(m_device->logi_device, &fence_info, nullptr, &m_frame_fences[i]), rendering_errc::kFailedCreateFence);
    }

    return {};
}

auto render_context::destroy_frame_resources_() -> void
{
    m_frame_data = {};

    for (std::size_t i{0U}; i < settings::kMaxFramesInFlight; ++i)
    {
        vkDestroySemaphore(m_device->logi_device, m_acq_semaphores[i], nullptr);
        vkDestroyFence(m_device->logi_device, m_frame_fences[i], nullptr);
    }
    m_acq_semaphores.fill(VK_NULL_HANDLE);
    m_frame_fences.fill(VK_NULL_HANDLE);
}

auto render_context::begin_frame() -> command_buffer*
{
    POLOS_PROFILE_ZONE("Begin frame");
    auto const framebuffer = m_window_surface->get_framebuffer_size();
    if (framebuffer.width == 0U || framebuffer.height == 0U)
    {
        return nullptr;
    }
    if (m_needs_swapchain_rebuild)
    {
        recreate_swapchain_(framebuffer);
        m_needs_swapchain_rebuild = false;
    }

    {
        POLOS_PROFILE_ZONE("Wait for frame fence");
        auto const wait_result = vkWaitForFences(m_device->logi_device, 1U, &m_frame_fences[m_current_frame_index], VK_TRUE, kFrameWaitNanoseconds);
        if (wait_result == VK_TIMEOUT)
        {
            return nullptr;
        }
        PL_ASSERT(wait_result == VK_SUCCESS, "Could not wait for the frame fence (VkResult: {}).", static_cast<int>(wait_result));
    }

    auto const acquire_result = m_swapchain->acquire_next_image({
        .semaphore = m_acq_semaphores[m_current_frame_index],
        .fence     = VK_NULL_HANDLE,
        .timeout   = kFrameWaitNanoseconds,
    });
    switch (acquire_result)
    {
        case VK_SUCCESS: break;
        case VK_SUBOPTIMAL_KHR:
            // Submit this frame to consume the acquire semaphore before rebuilding.
            m_needs_swapchain_rebuild = true;
            break;
        case VK_ERROR_OUT_OF_DATE_KHR: m_needs_swapchain_rebuild = true; return nullptr;
        case VK_NOT_READY:
        case VK_TIMEOUT: return nullptr;
        default: PL_ASSERT(false, "Could not acquire a swapchain image (VkResult: {}).", static_cast<int>(acquire_result));
    }

    m_swapchain_image_index = m_swapchain->get_current_image_index();

    auto& frame   = m_frame_data[m_current_frame_index];
    auto& cmd_buf = frame.current_cmd_buf;

    VkCommandBuffer                handle = cmd_buf.get_handle();
    VkCommandBufferBeginInfo const begin_info{
        .sType            = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .pNext            = nullptr,
        .flags            = 0U,
        .pInheritanceInfo = nullptr,
    };

    vkResetCommandBuffer(handle, 0U);
    PL_ASSERT(vkBeginCommandBuffer(handle, &begin_info) == VK_SUCCESS, "Could not begin recording the frame command buffer.");

#if defined(ENABLE_PROFILING)
    if (m_gpu_profile_context != nullptr)
    {
        TracyVkCollect(m_gpu_profile_context, handle);
    }
#endif

    m_is_recording = true;

    frame.frame_slot     = m_current_frame_index;
    frame.sc_image_index = m_swapchain_image_index;
    frame.sc_image       = m_swapchain->get_current_image_resource();
    frame.sc_image_view  = m_swapchain->get_current_image_view();

    m_render_compositor->prepare(frame);
    {
        POLOS_PROFILE_ZONE("Prepare ImGui frame");
        gui::backend::begin_frame();
    }

    return &cmd_buf;
}

auto render_context::end_frame() -> frame_statistics
{
    POLOS_PROFILE_ZONE("End frame");
    frame_statistics statistics;
    statistics.draw_calls = m_render_compositor->record(m_frame_data[m_current_frame_index]);

    VkCommandBuffer handle = m_frame_data[m_current_frame_index].current_cmd_buf.get_handle();
    PL_ASSERT(vkEndCommandBuffer(handle) == VK_SUCCESS, "Could not finish recording the frame command buffer.");

    std::array<VkPipelineStageFlags, 1> const wait_stages = {VK_PIPELINE_STAGE_TRANSFER_BIT};

    VkSubmitInfo const submit_info{
        .sType                = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .pNext                = nullptr,
        .waitSemaphoreCount   = 1U,
        .pWaitSemaphores      = &m_acq_semaphores[m_current_frame_index],
        .pWaitDstStageMask    = wait_stages.data(),
        .commandBufferCount   = 1U,
        .pCommandBuffers      = &handle,
        .signalSemaphoreCount = 1U,
        .pSignalSemaphores    = &m_submit_semaphores[m_swapchain_image_index],
    };

    {
        POLOS_PROFILE_ZONE("Submit frame to graphics queue");
        vkResetFences(m_device->logi_device, 1U, &m_frame_fences[m_current_frame_index]);
        PL_ASSERT(
            vkQueueSubmit(m_device->gfx_queue, 1U, &submit_info, m_frame_fences[m_current_frame_index]) == VK_SUCCESS,
            "Could not submit the frame command buffer to the graphics queue.");
    }
    m_is_recording = false;

    auto const present_result = m_swapchain->queue_present(m_submit_semaphores[m_swapchain_image_index]);
    if (present_result == VK_SUBOPTIMAL_KHR || present_result == VK_ERROR_OUT_OF_DATE_KHR)
    {
        m_needs_swapchain_rebuild = true;
    }
    else
    {
        PL_ASSERT(present_result == VK_SUCCESS, "Could not present the swapchain image (VkResult: {}).", static_cast<int>(present_result));
    }

    m_current_frame_index = (m_current_frame_index + 1) % settings::kMaxFramesInFlight;

    return statistics;
}

auto render_context::begin_single_time_commands() -> command_buffer
{
    VkCommandBufferAllocateInfo const alloc_info{
        .sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .pNext              = nullptr,
        .commandPool        = m_device->command_pool,
        .level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = 1U,
    };

    VkCommandBuffer handle{VK_NULL_HANDLE};
    if (VK_SUCCESS != vkAllocateCommandBuffers(m_device->logi_device, &alloc_info, &handle))
    {
        LogError("Could not allocate command buffer for single time commands!");
        return {};
    }

    VkCommandBufferBeginInfo const begin_info{
        .sType            = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .pNext            = nullptr,
        .flags            = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
        .pInheritanceInfo = nullptr,
    };

    if (VK_SUCCESS != vkBeginCommandBuffer(handle, &begin_info))
    {
        LogError("Could not begin command buffer for single time commands!");
        vkFreeCommandBuffers(m_device->logi_device, m_device->command_pool, 1U, &handle);
        return {};
    }

    return command_buffer{handle};
}

auto render_context::end_single_time_commands(command_buffer& t_cmd_buf) -> bool
{
    VkCommandBuffer handle = t_cmd_buf.get_handle();
    t_cmd_buf              = {};

    if (VK_SUCCESS != vkEndCommandBuffer(handle))
    {
        LogError("Could not end single-time command buffer!");
        vkFreeCommandBuffers(m_device->logi_device, m_device->command_pool, 1U, &handle);
        return false;
    }

    VkSubmitInfo const submit_info{
        .sType                = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .pNext                = nullptr,
        .waitSemaphoreCount   = 0U,
        .pWaitSemaphores      = nullptr,
        .pWaitDstStageMask    = nullptr,
        .commandBufferCount   = 1U,
        .pCommandBuffers      = &handle,
        .signalSemaphoreCount = 0U,
        .pSignalSemaphores    = nullptr,
    };

    if (VK_SUCCESS != vkQueueSubmit(m_device->gfx_queue, 1U, &submit_info, VK_NULL_HANDLE))
    {
        LogError("Could not submit single-time command buffer to queue!");
        vkFreeCommandBuffers(m_device->logi_device, m_device->command_pool, 1U, &handle);
        return false;
    }
    auto const wait_result = vkQueueWaitIdle(m_device->gfx_queue);

    vkFreeCommandBuffers(m_device->logi_device, m_device->command_pool, 1U, &handle);
    if (wait_result != VK_SUCCESS)
    {
        LogError("Could not wait for single-time commands to complete!");
        return false;
    }
    return true;
}

auto render_context::is_initialized() -> bool
{
    return m_is_initialized;
}


#if defined(ENABLE_PROFILING)
auto render_context::get_gpu_profile_context() -> tracy::VkCtx*
{
    return m_gpu_profile_context;
}
#endif

auto render_context::recreate_swapchain_(platform::framebuffer_size const& t_fb_size) -> void
{
    POLOS_PROFILE_ZONE("Recreate swapchain");
    vkDeviceWaitIdle(m_device->logi_device);
    LogTrace("Recreating swapchain...");

    destroy_swapchain_();

    {
        auto const res = create_swapchain_(t_fb_size);
        PL_ASSERT(res.has_value(), "Failed to recreate the swapchain after destroying the old swapchain.");
    }

    {
        auto const res = m_render_compositor->recreate_targets();
        PL_ASSERT(res.has_value(), "Failed to recreate render targets after releasing the old targets.");
    }
}

auto render_context::shutdown() -> result<void>
{
    if (m_device && m_device->logi_device != VK_NULL_HANDLE)
    {
        LogInfo("Waiting for device idle to destroy Vulkan RenderContext...");
        vkDeviceWaitIdle(m_device->logi_device);
    }

    if (m_is_recording)
    {
        vkEndCommandBuffer(m_frame_data[m_current_frame_index].current_cmd_buf.get_handle());
        m_is_recording = false;
    }

#if defined(ENABLE_PROFILING)
    if (m_gpu_profile_context != nullptr)
    {
        // The device is idle here, so all remaining timestamp results can be sent to Tracy.
        if (auto cmd_buf = begin_single_time_commands(); cmd_buf)
        {
            TracyVkCollect(m_gpu_profile_context, cmd_buf.get_handle());
            std::ignore = end_single_time_commands(cmd_buf);
        }
        TracyVkDestroy(m_gpu_profile_context);
        m_gpu_profile_context = nullptr;
    }
#endif

    destroy_subsystems(m_subsystems, m_initialized_subsystems);
    m_subsystems = {};

    m_render_compositor.reset();
    m_model_cache.reset();
    m_material_cache.reset();
    m_texture_cache.reset();
    m_mesh_cache.reset();
    m_swapchain.reset();
    m_device.reset();
    m_context.reset();
    m_window_surface          = nullptr;
    m_is_initialized          = false;
    m_needs_swapchain_rebuild = false;
    m_current_frame_index     = 0U;
    m_swapchain_image_index   = 0U;

    return {};
}

}// namespace polos::rendering
