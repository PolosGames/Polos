///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/rendering/vk/vulkan_render_pass.hpp"

#include "polos/rendering/vk/command_buffer.hpp"
#include "polos/rendering/vk/vulkan_utils.hpp"

#include <utility>

namespace polos::rendering
{

vulkan_render_pass::vulkan_render_pass(VkDevice t_device, VkRenderPass t_handle)
    : m_device{t_device},
      m_handle{t_handle}
{}

vulkan_render_pass::vulkan_render_pass(vulkan_render_pass&& t_other) noexcept
    : m_device{std::exchange(t_other.m_device, VK_NULL_HANDLE)},
      m_handle{std::exchange(t_other.m_handle, VK_NULL_HANDLE)}
{}

auto vulkan_render_pass::operator=(vulkan_render_pass&& t_other) noexcept -> vulkan_render_pass&
{
    if (this != &t_other)
    {
        vulkan_render_pass previous{std::move(*this)};
        m_device = std::exchange(t_other.m_device, VK_NULL_HANDLE);
        m_handle = std::exchange(t_other.m_handle, VK_NULL_HANDLE);
    }

    return *this;
}

vulkan_render_pass::~vulkan_render_pass()
{
    if (m_handle != VK_NULL_HANDLE)
    {
        vkDestroyRenderPass(m_device, m_handle, nullptr);
    }
}

auto vulkan_render_pass::get_handle() const -> VkRenderPass
{
    return m_handle;
}

void vulkan_render_pass::begin(
    command_buffer&                     t_cmd_buf,
    VkFramebuffer                       t_framebuffer,
    VkRect2D const&                     t_render_area,
    std::span<VkClearValue const> const t_clear_values,
    VkSubpassContents const             t_contents) const
{
    VkRenderPassBeginInfo const begin_info{
        .sType           = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
        .pNext           = nullptr,
        .renderPass      = m_handle,
        .framebuffer     = t_framebuffer,
        .renderArea      = t_render_area,
        .clearValueCount = to_vk_size(t_clear_values.size()),
        .pClearValues    = t_clear_values.data(),
    };

    t_cmd_buf.begin_render_pass_(begin_info, t_contents);
}

}// namespace polos::rendering
