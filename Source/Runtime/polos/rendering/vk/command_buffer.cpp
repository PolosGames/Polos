///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/rendering/vk/command_buffer.hpp"

#include "polos/rendering/vk/dependency_info_builder.hpp"
#include "polos/rendering/vk/vulkan_render_pass.hpp"
#include "polos/rendering/vk/vulkan_utils.hpp"

namespace polos::rendering
{

command_buffer::command_buffer(VkCommandBuffer t_handle)
    : m_handle{t_handle}
{}

command_buffer::operator bool() const
{
    return m_handle != VK_NULL_HANDLE;
}

auto command_buffer::get_handle() const -> VkCommandBuffer
{
    return m_handle;
}

void command_buffer::begin_render_pass(
    vulkan_render_pass const&           t_render_pass,
    VkFramebuffer                       t_framebuffer,
    VkRect2D const&                     t_render_area,
    std::span<VkClearValue const> const t_clear_values,
    VkSubpassContents const             t_contents)
{
    t_render_pass.begin(*this, t_framebuffer, t_render_area, t_clear_values, t_contents);
}

void command_buffer::begin_render_pass_(VkRenderPassBeginInfo const& t_info, VkSubpassContents const t_contents) const
{
    vkCmdBeginRenderPass(m_handle, &t_info, t_contents);
}

void command_buffer::end_render_pass() const
{
    vkCmdEndRenderPass(m_handle);
}

void command_buffer::set_scissor(VkRect2D const& t_scissor) const
{
    vkCmdSetScissor(m_handle, 0U, 1U, &t_scissor);
}

void command_buffer::set_viewport(VkViewport const& t_viewport) const
{
    vkCmdSetViewport(m_handle, 0U, 1U, &t_viewport);
}

void command_buffer::bind_pipeline(VkPipelineBindPoint const t_bind_point, VkPipeline t_pipeline) const
{
    vkCmdBindPipeline(m_handle, t_bind_point, t_pipeline);
}

void command_buffer::bind_descriptor_sets(
    VkPipelineBindPoint const              t_bind_point,
    VkPipelineLayout                       t_layout,
    std::uint32_t const                    t_first_set,
    std::span<VkDescriptorSet const> const t_sets) const
{
    vkCmdBindDescriptorSets(m_handle, t_bind_point, t_layout, t_first_set, to_vk_size(t_sets.size()), t_sets.data(), 0U, nullptr);
}

void command_buffer::bind_vertex_buffer(VkBuffer t_buffer, VkDeviceSize const t_offset, std::uint32_t const t_binding) const
{
    vkCmdBindVertexBuffers(m_handle, t_binding, 1U, &t_buffer, &t_offset);
}

void command_buffer::bind_index_buffer(VkBuffer t_buffer, VkDeviceSize const t_offset, VkIndexType const t_index_type) const
{
    vkCmdBindIndexBuffer(m_handle, t_buffer, t_offset, t_index_type);
}

void command_buffer::push_constants(
    VkPipelineLayout                 t_layout,
    VkShaderStageFlags const         t_stages,
    std::uint32_t const              t_offset,
    std::span<std::byte const> const t_data) const
{
    vkCmdPushConstants(m_handle, t_layout, t_stages, t_offset, to_vk_size(t_data.size()), t_data.data());
}

void command_buffer::dispatch(std::uint32_t const t_group_count_x, std::uint32_t const t_group_count_y, std::uint32_t const t_group_count_z) const
{
    vkCmdDispatch(m_handle, t_group_count_x, t_group_count_y, t_group_count_z);
}

void command_buffer::draw_indexed(
    std::uint32_t const t_index_count,
    std::uint32_t const t_instance_count,
    std::uint32_t const t_first_index,
    std::int32_t const  t_vertex_offset,
    std::uint32_t const t_first_instance) const
{
    vkCmdDrawIndexed(m_handle, t_index_count, t_instance_count, t_first_index, t_vertex_offset, t_first_instance);
}

void command_buffer::draw_indexed_indirect(VkBuffer t_buffer, VkDeviceSize const t_offset, std::uint32_t const t_draw_count, std::uint32_t const t_stride) const
{
    vkCmdDrawIndexedIndirect(m_handle, t_buffer, t_offset, t_draw_count, t_stride);
}

void command_buffer::pipeline_barrier(
    VkPipelineStageFlags const                   t_src_stages,
    VkPipelineStageFlags const                   t_dst_stages,
    std::span<VkBufferMemoryBarrier const> const t_buffer_barriers,
    std::span<VkImageMemoryBarrier const> const  t_image_barriers) const
{
    vkCmdPipelineBarrier(
        m_handle, t_src_stages, t_dst_stages, 0U, 0U, nullptr, to_vk_size(t_buffer_barriers.size()), t_buffer_barriers.data(),
        to_vk_size(t_image_barriers.size()), t_image_barriers.data());
}

void command_buffer::pipeline_barrier2(dependency_info const& t_info) const
{
    VkDependencyInfo const& info = t_info.get_info();
    vkCmdPipelineBarrier2(m_handle, &info);
}

void command_buffer::copy_buffer(VkBuffer t_source, VkBuffer t_destination, VkBufferCopy const& t_region) const
{
    vkCmdCopyBuffer(m_handle, t_source, t_destination, 1U, &t_region);
}

void command_buffer::copy_buffer_to_image(VkBuffer t_source, VkImage t_destination, VkImageLayout const t_layout, VkBufferImageCopy const& t_region) const
{
    vkCmdCopyBufferToImage(m_handle, t_source, t_destination, t_layout, 1U, &t_region);
}

void command_buffer::blit_image2(VkBlitImageInfo2 const& t_info) const
{
    vkCmdBlitImage2(m_handle, &t_info);
}

}// namespace polos::rendering
