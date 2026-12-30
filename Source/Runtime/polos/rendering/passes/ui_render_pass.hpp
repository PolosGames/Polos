///
/// Copyright (c) 2026 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_UI_RENDER_PASS_HPP
#define POLOS_RENDERING_UI_RENDER_PASS_HPP

#include "polos/rendering/settings.hpp"
#include "polos/rendering/vk/vulkan_render_pass.hpp"

#include <vulkan/vulkan.h>

#include <array>
#include <cstdint>

namespace polos::rendering
{

class ui_render_pass
{
public:
    struct inputs
    {
        std::uint32_t   frame_slot;
        command_buffer& cmd_buf;
        VkImageView     color_view;
        VkExtent2D      extent;
    };

    ui_render_pass() = default;
    ~ui_render_pass();

    ui_render_pass(ui_render_pass const&)                    = delete;
    ui_render_pass(ui_render_pass&&)                         = delete;
    auto operator=(ui_render_pass const&) -> ui_render_pass& = delete;
    auto operator=(ui_render_pass&&) -> ui_render_pass&      = delete;

    auto create(VkFormat t_color_format) -> bool;
    auto release_framebuffers() -> void;
    auto record(inputs const& t_inputs) -> void;
private:
    vulkan_render_pass                                      m_render_pass;
    std::array<VkFramebuffer, settings::kMaxFramesInFlight> m_framebuffers{};
};

}// namespace polos::rendering

#endif// POLOS_RENDERING_UI_RENDER_PASS_HPP
