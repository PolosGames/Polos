///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_RENDER_CONTEXT_HPP
#define POLOS_RENDERING_RENDER_CONTEXT_HPP

#include "polos/polos_api.hpp"
#include "polos/rendering/render_subsystem.hpp"
#include "polos/rendering/settings.hpp"
#include "polos/rendering/vk/frame_data.hpp"
#include "polos/rendering/vk/i_render_context.hpp"
#include "polos/rendering/vk/queue_family_indices.hpp"
#include "polos/utils/error_code.hpp"

#include <vulkan/vulkan.h>

#include <array>
#include <cstddef>
#include <memory>

#if defined(ENABLE_PROFILING)
namespace tracy
{
class VkCtx;
}
#endif

namespace polos::platform
{
class platform_manager;
}// namespace polos::platform

namespace polos::ecs
{
}// namespace polos::ecs

namespace polos::rendering
{

class vulkan_context;
class vulkan_device;
class vulkan_swapchain;
class render_compositor;
class texture_cache;
class mesh_cache;
class material_cache;
class model_cache;

class POLOS_API render_context : public i_render_context
{
public:
    [[nodiscard]] static auto get() -> render_context&;

    render_context();
    ~render_context() override;
    render_context(render_context&&)            = delete;
    render_context(render_context&)             = delete;
    render_context& operator=(render_context&&) = delete;
    render_context& operator=(render_context&)  = delete;

    auto initialize(platform::i_window_surface& t_surface) -> result<void> override;
    auto shutdown() -> result<void> override;

    auto begin_frame() -> command_buffer* override;
    auto end_frame() -> frame_statistics override;

    [[nodiscard]] auto is_initialized() -> bool;

    [[nodiscard]] auto begin_single_time_commands() -> command_buffer;
    [[nodiscard]] auto end_single_time_commands(command_buffer& t_cmd_buf) -> bool;

#if defined(ENABLE_PROFILING)
    auto get_gpu_profile_context() -> tracy::VkCtx*;
#endif
private:
    friend class platform::platform_manager;
    static render_context* s_render_context;

    auto create_swapchain_(platform::framebuffer_size const& t_fb_size) -> result<void>;
    auto destroy_swapchain_() -> void;
    auto recreate_swapchain_(platform::framebuffer_size const& t_fb_size) -> void;
    auto create_frame_resources_() -> result<void>;
    auto destroy_frame_resources_() -> void;

    platform::i_window_surface*        m_window_surface{nullptr};
    std::unique_ptr<vulkan_context>    m_context;
    std::unique_ptr<vulkan_device>     m_device;
    std::unique_ptr<vulkan_swapchain>  m_swapchain;
    std::unique_ptr<texture_cache>     m_texture_cache;
    std::unique_ptr<render_compositor> m_render_compositor;
    std::unique_ptr<mesh_cache>        m_mesh_cache;
    std::unique_ptr<material_cache>    m_material_cache;
    std::unique_ptr<model_cache>       m_model_cache;

    std::array<VkFence, settings::kMaxFramesInFlight>     m_frame_fences{};
    std::array<VkSemaphore, settings::kMaxFramesInFlight> m_acq_semaphores{};
    std::vector<VkSemaphore>                              m_submit_semaphores;
    std::uint32_t                                         m_current_frame_index{0U};
    std::uint32_t                                         m_swapchain_image_index{0U};

    std::array<frame_data, settings::kMaxFramesInFlight> m_frame_data;

    std::array<subsystem_entry, 9U> m_subsystems{};
    std::size_t                     m_initialized_subsystems{0U};

#if defined(ENABLE_PROFILING)
    tracy::VkCtx* m_gpu_profile_context{nullptr};
#endif

    bool m_needs_swapchain_rebuild{false};

    bool m_is_initialized{false};
    bool m_is_recording{false};
};

}// namespace polos::rendering

#endif// POLOS_RENDERING_RENDER_CONTEXT_HPP
