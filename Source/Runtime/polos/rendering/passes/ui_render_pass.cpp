///
/// Copyright (c) 2026 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/rendering/passes/ui_render_pass.hpp"

#include "polos/gui/backend.hpp"
#include "polos/rendering/common.hpp"
#include "polos/rendering/vk/command_buffer.hpp"
#include "polos/rendering/vk/render_pass_builder.hpp"
#include "polos/rendering/vk/vulkan_device.hpp"
#include "polos/rendering/vk/vulkan_utils.hpp"
#include "polos/utils/assert.hpp"

#include <utility>

namespace polos::rendering
{
namespace
{
auto create_render_pass(VkFormat const t_color_format) -> vulkan_render_pass
{
    render_pass_builder builder;
    builder.add_attachment({
        .format         = t_color_format,
        .samples        = kSceneSampleCount,
        .load_op        = VK_ATTACHMENT_LOAD_OP_LOAD,
        .store_op       = VK_ATTACHMENT_STORE_OP_STORE,
        .initial_layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        .final_layout   = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
    });

    builder.add_subpass()
        .add_color_reference({
            .attachment = 0U,
            .layout     = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        })
        .add_dependency({
            .src_subpass     = VK_SUBPASS_EXTERNAL,
            .dst_subpass     = 0U,
            .src_stage_mask  = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            .src_access_mask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
            .dst_stage_mask  = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            .dst_access_mask = VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
        })
        .add_dependency({
            .src_subpass     = 0U,
            .dst_subpass     = VK_SUBPASS_EXTERNAL,
            .src_stage_mask  = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            .src_access_mask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
            .dst_stage_mask  = VK_PIPELINE_STAGE_2_TRANSFER_BIT,
            .dst_access_mask = VK_ACCESS_2_TRANSFER_READ_BIT,
        });

    return builder.finalize();
}
}// namespace

auto ui_render_pass::create(VkFormat t_color_format) -> bool
{
    auto pass = create_render_pass(t_color_format);
    if (pass.get_handle() == VK_NULL_HANDLE)
    {
        return false;
    }

    if (!gui::backend::initialize(pass.get_handle()))
    {
        return false;
    }

    m_render_pass = std::move(pass);
    return true;
}

ui_render_pass::~ui_render_pass()
{
    if (m_render_pass.get_handle() != VK_NULL_HANDLE)
    {
        gui::backend::shutdown();
        release_framebuffers();
    }
}

auto ui_render_pass::release_framebuffers() -> void
{
    auto* const device = vulkan_device::get().logi_device;
    for (auto& framebuffer : m_framebuffers)
    {
        vkDestroyFramebuffer(device, framebuffer, nullptr);
        framebuffer = VK_NULL_HANDLE;
    }
}

auto ui_render_pass::record(inputs const& t_inputs) -> void
{
    auto& framebuffer = m_framebuffers[t_inputs.frame_slot];
    if (framebuffer == VK_NULL_HANDLE)
    {
        std::array attachments{t_inputs.color_view};
        framebuffer = util::create_framebuffer(m_render_pass.get_handle(), attachments, t_inputs.extent);
        PL_ASSERT(framebuffer != VK_NULL_HANDLE, "Could not create the GUI framebuffer.");
    }

    auto& cmd_buf = t_inputs.cmd_buf;
    cmd_buf.begin_render_pass(m_render_pass, framebuffer, {.offset = {0, 0}, .extent = t_inputs.extent});
    gui::backend::record_draw_data(cmd_buf);
    cmd_buf.end_render_pass();
}

}// namespace polos::rendering
