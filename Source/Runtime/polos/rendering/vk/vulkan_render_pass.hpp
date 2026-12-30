///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_VK_VULKAN_RENDER_PASS_HPP
#define POLOS_RENDERING_VK_VULKAN_RENDER_PASS_HPP

#include "polos/polos_api.hpp"

#include <vulkan/vulkan.h>

#include <span>

namespace polos::rendering
{

class command_buffer;

class POLOS_API vulkan_render_pass
{
public:
    vulkan_render_pass()                          = default;
    vulkan_render_pass(vulkan_render_pass const&) = delete;
    vulkan_render_pass(vulkan_render_pass&& t_other) noexcept;
    auto operator=(vulkan_render_pass const&) -> vulkan_render_pass& = delete;
    auto operator=(vulkan_render_pass&& t_other) noexcept -> vulkan_render_pass&;
    ~vulkan_render_pass();

    [[nodiscard]] auto get_handle() const -> VkRenderPass;

    void begin(
        command_buffer&               t_cmd_buf,
        VkFramebuffer                 t_framebuffer,
        VkRect2D const&               t_render_area,
        std::span<VkClearValue const> t_clear_values = {},
        VkSubpassContents             t_contents     = VK_SUBPASS_CONTENTS_INLINE) const;
private:
    friend class render_pass_builder;

    vulkan_render_pass(VkDevice t_device, VkRenderPass t_handle);

    VkDevice     m_device{VK_NULL_HANDLE};
    VkRenderPass m_handle{VK_NULL_HANDLE};
};

}// namespace polos::rendering

#endif// POLOS_RENDERING_VK_VULKAN_RENDER_PASS_HPP
