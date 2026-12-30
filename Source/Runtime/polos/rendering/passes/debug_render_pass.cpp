///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/rendering/passes/debug_render_pass.hpp"

#include "polos/rendering/common.hpp"
#include "polos/rendering/compositor/frame_targets.hpp"
#include "polos/rendering/passes/debug_geometry.hpp"
#include "polos/rendering/vertex/debug_vertex.hpp"
#include "polos/rendering/vk/command_buffer.hpp"
#include "polos/rendering/vk/descriptor_binding.hpp"
#include "polos/rendering/vk/descriptor_pool_builder.hpp"
#include "polos/rendering/vk/graphics_pipeline_builder.hpp"
#include "polos/rendering/vk/render_pass_builder.hpp"
#include "polos/rendering/vk/vulkan_device.hpp"
#include "polos/rendering/vk/vulkan_profiling.hpp"
#include "polos/rendering/vk/vulkan_utils.hpp"
#include "polos/utils/assert.hpp"

#include <algorithm>
#include <limits>
#include <utility>

namespace polos::rendering
{
namespace
{

constexpr uint32_t kSet0{0U};
constexpr uint32_t kPrimitiveCount  = static_cast<uint32_t>(kDebugPrimitiveCount);
constexpr uint32_t kDescriptorCount = settings::kMaxFramesInFlight * kPrimitiveCount;

constexpr descriptor_binding kBindingUboCamera{
    .type    = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
    .set     = kSet0,
    .binding = 0U,
};
constexpr descriptor_binding kBindingSsboInstances{.set = kSet0, .binding = 1U};

auto descriptor_index(uint32_t t_frame_slot, uint32_t t_primitive) -> uint32_t
{
    return t_frame_slot * kPrimitiveCount + t_primitive;
}

}// namespace

debug_render_pass::debug_render_pass(
    std::shared_ptr<shader const> t_vertex_shader,
    std::shared_ptr<shader const> t_fragment_shader,
    std::span<buffer*>            t_camera_uniforms)
{
    PL_ASSERT(t_camera_uniforms.size() == settings::kMaxFramesInFlight, "Expected one camera buffer per frame slot");

    std::array const geometries{
        detail::create_debug_sphere_geometry(),
        detail::create_debug_circle_geometry(),
        detail::create_debug_cube_geometry(),
    };
    for (std::size_t i{0U}; i < geometries.size(); ++i)
    {
        auto const& geometry = geometries[i];
        auto&       mesh     = m_meshes[i];
        mesh.vertices        = buffer::create_fixed_vertex_buffer(std::as_bytes(std::span{geometry.vertices}));
        mesh.indices         = buffer::create_fixed_index_buffer(std::as_bytes(std::span{geometry.indices}));
        mesh.index_count     = static_cast<uint32_t>(geometry.indices.size());
        PL_ASSERT(mesh.vertices != nullptr && mesh.indices != nullptr, "Failed to create debug wire mesh");
    }

    {
        descriptor_pool_builder builder;
        builder.add_pool_size(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, kDescriptorCount);
        builder.add_pool_size(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, kDescriptorCount);
        builder.add_set(kDescriptorCount)
            .add_binding({
                .binding            = kBindingUboCamera.binding,
                .descriptorType     = kBindingUboCamera.type,
                .descriptorCount    = 1U,
                .stageFlags         = VK_SHADER_STAGE_VERTEX_BIT,
                .pImmutableSamplers = nullptr,
            })
            .add_binding({
                .binding            = kBindingSsboInstances.binding,
                .descriptorType     = kBindingSsboInstances.type,
                .descriptorCount    = 1U,
                .stageFlags         = VK_SHADER_STAGE_VERTEX_BIT,
                .pImmutableSamplers = nullptr,
            });
        m_desc_pool = builder.finalize();
    }

    {
        render_pass_builder builder;
        builder.add_attachment({
            .format         = kSceneColorFormat,
            .samples        = kSceneSampleCount,
            .load_op        = VK_ATTACHMENT_LOAD_OP_LOAD,
            .store_op       = VK_ATTACHMENT_STORE_OP_STORE,
            .initial_layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            .final_layout   = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        });
        builder.add_subpass()
            .add_color_reference({
                .attachment  = 0U,
                .layout      = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                .aspect_mask = VK_IMAGE_ASPECT_COLOR_BIT,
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
                .dst_stage_mask  = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                .dst_access_mask = VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
            });
        m_render_pass = builder.finalize();
        PL_ASSERT(m_render_pass.get_handle() != VK_NULL_HANDLE, "Failed to create debug render pass");
    }

    {
        graphics_pipeline_builder builder;
        builder.set_name("pipeline.debug"_sid);
        builder.add_shader(std::move(t_vertex_shader));
        builder.add_shader(std::move(t_fragment_shader));
        builder.set_vertex_input(debug_vertex::create_vertex_input_description());
        builder.set_topology(VK_PRIMITIVE_TOPOLOGY_LINE_LIST);
        builder.set_rasterization(VK_POLYGON_MODE_FILL, VK_CULL_MODE_NONE, VK_FRONT_FACE_COUNTER_CLOCKWISE);
        builder.set_multisampling(kSceneSampleCount);
        builder.set_depth_state(VK_FALSE, VK_FALSE, VK_COMPARE_OP_ALWAYS);
        builder.set_render_pass(m_render_pass.get_handle());
        builder.add_color_attachment({
            .blendEnable         = VK_FALSE,
            .srcColorBlendFactor = VK_BLEND_FACTOR_ONE,
            .dstColorBlendFactor = VK_BLEND_FACTOR_ZERO,
            .colorBlendOp        = VK_BLEND_OP_ADD,
            .srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
            .dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO,
            .alphaBlendOp        = VK_BLEND_OP_ADD,
            .colorWriteMask      = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT,
        });
        builder.add_descriptor_set_layout(m_desc_pool.get_set_layout_at_index(kSet0));
        m_debug_pipeline = builder.finalize();
        PL_ASSERT(m_debug_pipeline.pipeline != VK_NULL_HANDLE, "Failed to finalize the debug graphics pipeline");
    }

    for (uint32_t frame_slot{0U}; frame_slot < settings::kMaxFramesInFlight; ++frame_slot)
    {
        for (uint32_t primitive{0U}; primitive < kPrimitiveCount; ++primitive)
        {
            m_desc_pool.update_buffers(
                kSet0, descriptor_index(frame_slot, primitive),
                {
                    {.binding = kBindingUboCamera.binding, .buffer = t_camera_uniforms[frame_slot]->buf},
                });
        }
    }
}

debug_render_pass::~debug_render_pass()
{
    release_framebuffers();
    vulkan_pipeline::reset(m_debug_pipeline);
}

auto debug_render_pass::create_framebuffers(std::span<frame_targets const> t_targets, VkExtent2D const& t_extent) -> void
{
    PL_ASSERT(t_targets.size() == m_framebuffers.size(), "Expected one debug framebuffer per frame slot");
    release_framebuffers();
    for (std::size_t i{0U}; i < t_targets.size(); ++i)
    {
        std::array attachments{t_targets[i].color_img_view};
        m_framebuffers[i] = util::create_framebuffer(m_render_pass.get_handle(), attachments, t_extent);
        PL_ASSERT(m_framebuffers[i] != VK_NULL_HANDLE, "Failed to create debug framebuffer");
    }
}

auto debug_render_pass::release_framebuffers() -> void
{
    auto* const device = vulkan_device::get().logi_device;
    for (auto& framebuffer : m_framebuffers)
    {
        vkDestroyFramebuffer(device, std::exchange(framebuffer, VK_NULL_HANDLE), nullptr);
    }
}

auto debug_render_pass::prepare(uint32_t t_frame_slot, debug_draw_queue const& t_queue) -> void
{
    POLOS_PROFILE_ZONE("Upload debug instances");
    for (uint32_t primitive{0U}; primitive < kPrimitiveCount; ++primitive)
    {
        auto const& instances = t_queue.batches[primitive];
        auto&       batch     = m_instance_batches[t_frame_slot][primitive];
        PL_ASSERT(instances.size() <= std::numeric_limits<uint32_t>::max(), "Too many debug instances");
        batch.count = static_cast<uint32_t>(instances.size());
        if (instances.empty())
        {
            continue;
        }

        VkDeviceSize const required_bytes = instances.size() * sizeof(debug_instance);
        if (!batch.buffer || batch.buffer->size < required_bytes)
        {
            // Only this frame slot's buffer is replaced, after its fence has completed.
            VkDeviceSize const capacity = std::max(required_bytes, batch.buffer ? batch.buffer->size * 2U : 0U);
            batch.buffer                = buffer::create({
                .size                = capacity,
                .usage               = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                .residence           = memory_residence::kHost,
                .host_access         = host_access_flags::kSeqWrite,
                .persistently_mapped = true,
                .resizable           = false,
            });
            PL_ASSERT(batch.buffer != nullptr, "Failed to create debug instance buffer");
            m_desc_pool.update_buffers(
                kSet0, descriptor_index(t_frame_slot, primitive),
                {
                    {.binding = kBindingSsboInstances.binding, .buffer = batch.buffer->buf},
                });
        }
        PL_ASSERT(batch.buffer->write(instances.data(), required_bytes), "Failed to upload debug instances");
    }
}

auto debug_render_pass::record(inputs const& t_inputs) -> int32_t
{
    auto const& batches = m_instance_batches[t_inputs.frame_slot];
    if (std::ranges::none_of(batches, [](auto const& t_batch) {
            return t_batch.count != 0U;
        }))
    {
        return 0;
    }

    POLOS_PROFILE_ZONE("Record debug wireframes");
    auto& cmd_buf = t_inputs.cmd_buf;
    POLOS_PROFILE_GPU_ZONE(cmd_buf.get_handle(), "GPU debug wireframes");
    cmd_buf.begin_render_pass(m_render_pass, m_framebuffers[t_inputs.frame_slot], t_inputs.render_area);
    cmd_buf.set_scissor(t_inputs.scissor);
    cmd_buf.set_viewport(t_inputs.viewport);
    cmd_buf.bind_pipeline(VK_PIPELINE_BIND_POINT_GRAPHICS, m_debug_pipeline.pipeline);

    int32_t draw_calls{0};
    for (uint32_t primitive{0U}; primitive < kPrimitiveCount; ++primitive)
    {
        auto const& batch = batches[primitive];
        if (batch.count == 0U)
        {
            continue;
        }
        auto const&      mesh = m_meshes[primitive];
        std::array const sets{m_desc_pool.get_set_handle(kSet0, descriptor_index(t_inputs.frame_slot, primitive))};
        cmd_buf.bind_descriptor_sets(VK_PIPELINE_BIND_POINT_GRAPHICS, m_debug_pipeline.layout, 0U, sets);
        cmd_buf.bind_vertex_buffer(mesh.vertices->buf, 0U);
        cmd_buf.bind_index_buffer(mesh.indices->buf, 0U, VK_INDEX_TYPE_UINT16);
        cmd_buf.draw_indexed(mesh.index_count, batch.count);
        ++draw_calls;
    }
    cmd_buf.end_render_pass();
    return draw_calls;
}

}// namespace polos::rendering
