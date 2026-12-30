///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_VK_COMMAND_BUFFER_HPP
#define POLOS_RENDERING_VK_COMMAND_BUFFER_HPP

#include "polos/polos_api.hpp"

#include <vulkan/vulkan.h>

#include <cstddef>
#include <cstdint>
#include <span>

namespace polos::rendering
{

class dependency_info;
class vulkan_render_pass;

class POLOS_API command_buffer
{
public:
    command_buffer() = default;
    explicit command_buffer(VkCommandBuffer t_handle);

    explicit operator bool() const;

    [[nodiscard]] auto get_handle() const -> VkCommandBuffer;

    void begin_render_pass(
        vulkan_render_pass const&     t_render_pass,
        VkFramebuffer                 t_framebuffer,
        VkRect2D const&               t_render_area,
        std::span<VkClearValue const> t_clear_values = {},
        VkSubpassContents             t_contents     = VK_SUBPASS_CONTENTS_INLINE);
    void end_render_pass() const;
    void set_scissor(VkRect2D const& t_scissor) const;
    void set_viewport(VkViewport const& t_viewport) const;

    void bind_pipeline(VkPipelineBindPoint t_bind_point, VkPipeline t_pipeline) const;
    void
    bind_descriptor_sets(VkPipelineBindPoint t_bind_point, VkPipelineLayout t_layout, std::uint32_t t_first_set, std::span<VkDescriptorSet const> t_sets) const;
    void bind_vertex_buffer(VkBuffer t_buffer, VkDeviceSize t_offset, std::uint32_t t_binding = 0U) const;
    void bind_index_buffer(VkBuffer t_buffer, VkDeviceSize t_offset, VkIndexType t_index_type) const;

    void push_constants(VkPipelineLayout t_layout, VkShaderStageFlags t_stages, std::uint32_t t_offset, std::span<std::byte const> t_data) const;
    void dispatch(std::uint32_t t_group_count_x, std::uint32_t t_group_count_y, std::uint32_t t_group_count_z) const;
    void draw_indexed(
        std::uint32_t t_index_count,
        std::uint32_t t_instance_count = 1U,
        std::uint32_t t_first_index    = 0U,
        std::int32_t  t_vertex_offset  = 0,
        std::uint32_t t_first_instance = 0U) const;
    void draw_indexed_indirect(VkBuffer t_buffer, VkDeviceSize t_offset, std::uint32_t t_draw_count, std::uint32_t t_stride) const;

    void pipeline_barrier(
        VkPipelineStageFlags                   t_src_stages,
        VkPipelineStageFlags                   t_dst_stages,
        std::span<VkBufferMemoryBarrier const> t_buffer_barriers,
        std::span<VkImageMemoryBarrier const>  t_image_barriers = {}) const;
    void pipeline_barrier2(dependency_info const& t_info) const;
    void copy_buffer(VkBuffer t_source, VkBuffer t_destination, VkBufferCopy const& t_region) const;
    void copy_buffer_to_image(VkBuffer t_source, VkImage t_destination, VkImageLayout t_layout, VkBufferImageCopy const& t_region) const;
    void blit_image2(VkBlitImageInfo2 const& t_info) const;
private:
    friend class vulkan_render_pass;

    void begin_render_pass_(VkRenderPassBeginInfo const& t_info, VkSubpassContents t_contents) const;

    VkCommandBuffer m_handle{VK_NULL_HANDLE};
};

}// namespace polos::rendering

#endif
