///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/rendering/passes/forward_shading_pass.hpp"

#include "polos/ecs/settings.hpp"
#include "polos/rendering/cache/mesh_cache.hpp"
#include "polos/rendering/cache/texture_cache.hpp"
#include "polos/rendering/common.hpp"
#include "polos/rendering/compositor/frame_targets.hpp"
#include "polos/rendering/push_constants/pl_push_constants.hpp"
#include "polos/rendering/push_constants/scene_light_info.hpp"
#include "polos/rendering/ssbo/light_instance.hpp"
#include "polos/rendering/vertex/mesh_vertex.hpp"
#include "polos/rendering/vk/command_buffer.hpp"
#include "polos/rendering/vk/compute_pipeline_builder.hpp"
#include "polos/rendering/vk/descriptor_pool_builder.hpp"
#include "polos/rendering/vk/graphics_pipeline_builder.hpp"
#include "polos/rendering/vk/render_pass_builder.hpp"
#include "polos/rendering/vk/vulkan_device.hpp"
#include "polos/rendering/vk/vulkan_profiling.hpp"
#include "polos/rendering/vk/vulkan_utils.hpp"
#include "polos/utils/assert.hpp"

#include <array>
#include <cstdint>
#include <span>
#include <utility>

namespace polos::rendering
{

namespace
{
constexpr std::size_t kIndirectBarrierIndex{0U};
constexpr std::size_t kInstanceBarrierIndex{1U};
constexpr std::size_t kMeshBoundsBarrierIndex{2U};

struct descriptor_binding
{
    VkDescriptorType type{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER};
    uint32_t         set{0U};
    uint32_t         binding{0U};
    uint32_t         count_per_frame{1U};
};

// Set0
constexpr uint32_t const kSet0{0U};

constexpr descriptor_binding const kBindingUboCamera{
    .type    = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
    .set     = 0U,
    .binding = 0U,
};
constexpr descriptor_binding const kBindingSsboLightInstances{.set = 0U, .binding = 1U};

// Set 1
constexpr uint32_t const kSet1{1U};
constexpr size_t const   kSet1BindingCount{3U};

constexpr descriptor_binding const kBindingSsboMeshInstance{.set = 1U, .binding = 0U};
constexpr descriptor_binding const kBindingSsboIndirectCommands{.set = 1U, .binding = 1U};
constexpr descriptor_binding const kBindingSsboMeshBounds{.set = 1U, .binding = 2U};


// Set 2
constexpr uint32_t const kSet2{2U};
constexpr size_t const   kSet2BindingCount{2U};

constexpr descriptor_binding const kBindingSsboVisibleMatrixIndices{.set = 2U, .binding = 0U};
constexpr descriptor_binding const kBindingSsboWorldMatrices{.set = 2U, .binding = 1U};


auto create_render_pass() -> vulkan_render_pass
{
    constexpr auto kStages =
        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
    constexpr auto kWrites    = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    constexpr auto kDepthRead = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT;

    render_pass_builder builder;
    builder
        .add_attachment({
            .format       = kSceneColorFormat,
            .samples      = kSceneSampleCount,
            .load_op      = VK_ATTACHMENT_LOAD_OP_CLEAR,
            .store_op     = VK_ATTACHMENT_STORE_OP_STORE,
            .final_layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        })
        .add_attachment({
            .format       = kSceneDepthFormat,
            .samples      = kSceneSampleCount,
            .load_op      = VK_ATTACHMENT_LOAD_OP_CLEAR,
            .store_op     = VK_ATTACHMENT_STORE_OP_STORE,
            .final_layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
        });

    builder.add_subpass()
        .add_color_reference({
            .attachment = 0U,
            .layout     = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        })
        .add_depth_reference({
            .attachment = 1U,
            .layout     = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
        })
        .add_dependency({
            .src_subpass     = VK_SUBPASS_EXTERNAL,
            .dst_subpass     = 0U,
            .src_stage_mask  = kStages,
            .src_access_mask = kWrites,
            .dst_stage_mask  = kStages,
            .dst_access_mask = kWrites | kDepthRead,
        })
        .add_dependency({
            .src_subpass     = 0U,
            .dst_subpass     = VK_SUBPASS_EXTERNAL,
            .src_stage_mask  = kStages,
            .src_access_mask = kWrites,
            .dst_stage_mask  = kStages,
            .dst_access_mask = kWrites | kDepthRead | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT,
        });

    auto pass = builder.finalize();
    PL_ASSERT(pass.get_handle() != VK_NULL_HANDLE, "Failed to create render pass for ForwardShadingPass");
    return pass;
}

auto build_descriptor_pool(descriptor_pool& t_pool)
{
    descriptor_pool_builder builder;
    builder.add_pool_size(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, settings::kMaxFramesInFlight);
    builder.add_pool_size(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, (1U + kSet1BindingCount + kSet2BindingCount) * settings::kMaxFramesInFlight);

    builder.add_set(settings::kMaxFramesInFlight)
        .add_binding({
            .binding            = kBindingUboCamera.binding,
            .descriptorType     = kBindingUboCamera.type,
            .descriptorCount    = 1U,
            .stageFlags         = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_COMPUTE_BIT,
            .pImmutableSamplers = nullptr,
        })
        .add_binding({
            .binding            = kBindingSsboLightInstances.binding,
            .descriptorType     = kBindingSsboLightInstances.type,
            .descriptorCount    = 1U,
            .stageFlags         = VK_SHADER_STAGE_FRAGMENT_BIT,
            .pImmutableSamplers = nullptr,
        });

    builder.add_set(settings::kMaxFramesInFlight)
        .add_binding({
            .binding            = kBindingSsboMeshInstance.binding,
            .descriptorType     = kBindingSsboMeshInstance.type,
            .descriptorCount    = 1U,
            .stageFlags         = VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_VERTEX_BIT,
            .pImmutableSamplers = nullptr,
        })
        .add_binding({
            .binding            = kBindingSsboIndirectCommands.binding,
            .descriptorType     = kBindingSsboIndirectCommands.type,
            .descriptorCount    = 1U,
            .stageFlags         = VK_SHADER_STAGE_COMPUTE_BIT,
            .pImmutableSamplers = nullptr,
        })
        .add_binding({
            .binding            = kBindingSsboMeshBounds.binding,
            .descriptorType     = kBindingSsboMeshBounds.type,
            .descriptorCount    = 1U,
            .stageFlags         = VK_SHADER_STAGE_COMPUTE_BIT,
            .pImmutableSamplers = nullptr,
        });

    builder.add_set(settings::kMaxFramesInFlight)
        .add_binding({
            .binding            = kBindingSsboVisibleMatrixIndices.binding,
            .descriptorType     = kBindingSsboVisibleMatrixIndices.type,
            .descriptorCount    = 1U,
            .stageFlags         = VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_VERTEX_BIT,
            .pImmutableSamplers = nullptr,
        })
        .add_binding({
            .binding            = kBindingSsboWorldMatrices.binding,
            .descriptorType     = kBindingSsboWorldMatrices.type,
            .descriptorCount    = 1U,
            .stageFlags         = VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_VERTEX_BIT,
            .pImmutableSamplers = nullptr,
        });

    t_pool = builder.finalize();
}

}// namespace

forward_shading_pass::forward_shading_pass(
    std::shared_ptr<shader const> t_vertex_shader,
    std::shared_ptr<shader const> t_fragment_shader,
    std::shared_ptr<shader const> t_main_comp_shader,
    std::span<buffer*>            t_camera_uniforms)
    : m_render_pass(create_render_pass())
{
    PL_ASSERT(t_camera_uniforms.size() == settings::kMaxFramesInFlight, "Expected one camera buffer per frame slot");
    build_descriptor_pool(m_desc_pool);

    std::array<VkDescriptorSetLayout, 4U> graphics_set_layouts{
        m_desc_pool.get_set_layout_at_index(kSet0),
        m_desc_pool.get_set_layout_at_index(kSet1),
        m_desc_pool.get_set_layout_at_index(kSet2),
        texture_cache::get().get_bindless_set_layout(),
    };

    {
        graphics_pipeline_builder builder;

        builder.set_name("pipeline.cube"_sid);
        builder.add_shader(std::move(t_vertex_shader));
        builder.add_shader(std::move(t_fragment_shader));

        builder.set_vertex_input(mesh_vertex::create_vertex_input_description());
        builder.set_rasterization(VK_POLYGON_MODE_FILL, VK_CULL_MODE_NONE, VK_FRONT_FACE_COUNTER_CLOCKWISE);
        builder.set_multisampling(kSceneSampleCount);

        builder.set_render_pass(m_render_pass.get_handle());
        builder.add_color_attachment({
            .blendEnable         = VK_FALSE,
            .srcColorBlendFactor = VK_BLEND_FACTOR_SRC_COLOR,
            .dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR,
            .colorBlendOp        = VK_BLEND_OP_ADD,
            .srcAlphaBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA,
            .dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
            .alphaBlendOp        = VK_BLEND_OP_ADD,
            .colorWriteMask      = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT,
        });
        builder.add_push_constant_range(
            VkPushConstantRange{
                .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,
                .offset     = 0U,
                .size       = sizeof(scene_light_info),
            });

        for (auto* const layout : graphics_set_layouts)
        {
            builder.add_descriptor_set_layout(layout);
        }

        m_pbr_pipeline = builder.finalize();
        PL_ASSERT(m_pbr_pipeline.pipeline != VK_NULL_HANDLE, "Failed to finalize the forward graphics pipeline");
    }

    {
        compute_pipeline_builder builder;

        builder.set_shader(std::move(t_main_comp_shader));
        builder.set_flags(VK_PIPELINE_CREATE_DISPATCH_BASE_BIT);

        for (auto* const layout : std::span{graphics_set_layouts}.first<3U>())
        {
            builder.add_descriptor_set_layout(layout);
        }

        builder.add_push_constant_range({
            .stageFlags = VK_SHADER_STAGE_COMPUTE_BIT,
            .offset     = 0U,
            .size       = sizeof(compute_cull_pc),
        });

        constexpr std::array kSpecializationEntries{
            VkSpecializationMapEntry{
                .constantID = 0U,
                .offset     = 0U,
                .size       = sizeof(kComputeWorkgroupSize),
            },
        };
        builder.set_specialization_constants(kSpecializationEntries, std::as_bytes(std::span{&kComputeWorkgroupSize, 1U}));

        m_compute_main_pipeline = builder.finalize();
        PL_ASSERT(m_compute_main_pipeline.pipeline != VK_NULL_HANDLE, "Failed to finalize the culling compute pipeline");
    }

    m_visible_matrix_indices_buffer = buffer::create(
        buffer_description{
            .size                = ecs::settings::kMaxEntities * sizeof(uint32_t),// ~4 MB
            .usage               = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
            .residence           = memory_residence::kDevice,
            .host_access         = host_access_flags::kNone,
            .persistently_mapped = false,
            .resizable           = false,
        });
    PL_ASSERT(nullptr != m_visible_matrix_indices_buffer, "Failed to create VisibleMatrixIndices buffer");

    m_world_matrices = buffer::create(
        buffer_description{
            .size                = ecs::settings::kMaxEntities * sizeof(glm::mat4),// ~64 MB
            .usage               = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
            .residence           = memory_residence::kDevice,
            .host_access         = host_access_flags::kNone,
            .persistently_mapped = false,
            .resizable           = false,
        });
    PL_ASSERT(nullptr != m_world_matrices, "Failed to create WorldMatrices buffer");

    for (uint32_t i{0U}; i < settings::kMaxFramesInFlight; ++i)
    {
        m_desc_pool.update_buffers(
            kSet0, i,
            {
                {.binding = kBindingUboCamera.binding, .buffer = t_camera_uniforms[i]->buf},
            });

        m_desc_pool.update_buffers(
            kSet2, i,
            {
                {.binding = kBindingSsboVisibleMatrixIndices.binding, .buffer = m_visible_matrix_indices_buffer->buf},
                {.binding = kBindingSsboWorldMatrices.binding, .buffer = m_world_matrices->buf},
            });
    }

    using scope = dependency_info_builder::scope;
    constexpr scope kHostWrite{
        .stages = VK_PIPELINE_STAGE_2_HOST_BIT,
        .access = VK_ACCESS_2_HOST_WRITE_BIT,
    };
    constexpr scope kPriorVertexRead{
        .stages = VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT,
        .access = VK_ACCESS_2_NONE,
    };
    constexpr scope kComputeRead{
        .stages = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
        .access = VK_ACCESS_2_SHADER_STORAGE_READ_BIT,
    };
    constexpr scope kComputeWrite{
        .stages = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
        .access = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
    };
    constexpr scope kIndirectRead{
        .stages = VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT,
        .access = VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT,
    };
    constexpr scope kVertexRead{
        .stages = VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT,
        .access = VK_ACCESS_2_SHADER_STORAGE_READ_BIT,
    };

    dependency_info_builder before_dispatch;
    before_dispatch
        .add_buffer_barrier(
            VK_NULL_HANDLE, scope{.stages = kHostWrite.stages | kIndirectRead.stages, .access = kHostWrite.access},
            scope{.stages = kComputeRead.stages, .access = kComputeRead.access | kComputeWrite.access})
        .add_buffer_barrier(VK_NULL_HANDLE, kHostWrite, kComputeRead)
        .add_buffer_barrier(VK_NULL_HANDLE, kHostWrite, kComputeRead)
        .add_buffer_barrier(m_visible_matrix_indices_buffer->buf, kPriorVertexRead, kComputeWrite)
        .add_buffer_barrier(m_world_matrices->buf, kPriorVertexRead, kComputeWrite);

    dependency_info_builder after_dispatch;
    after_dispatch.add_buffer_barrier(VK_NULL_HANDLE, kComputeWrite, kIndirectRead)
        .add_buffer_barrier(m_visible_matrix_indices_buffer->buf, kComputeWrite, kVertexRead)
        .add_buffer_barrier(m_world_matrices->buf, kComputeWrite, kVertexRead);

    compute_dependencies const dependencies{
        .before_dispatch = std::move(before_dispatch).finalize(),
        .after_dispatch  = std::move(after_dispatch).finalize(),
    };
    m_compute_dependencies.fill(dependencies);
}

forward_shading_pass::~forward_shading_pass()
{
    release_framebuffers();
    vulkan_pipeline::reset(m_pbr_pipeline);
    vulkan_pipeline::reset(m_compute_main_pipeline);
}

auto forward_shading_pass::create_framebuffers(std::span<frame_targets const> t_targets, VkExtent2D const& t_sc_extent) -> void
{
    for (std::size_t i{0U}; i < t_targets.size(); ++i)
    {
        std::array attachments{t_targets[i].color_img_view, t_targets[i].depth_img_view};

        m_framebuffers[i] = util::create_framebuffer(m_render_pass.get_handle(), attachments, t_sc_extent);
    }
}

auto forward_shading_pass::release_framebuffers() -> void
{
    auto* const device = vulkan_device::get().logi_device;
    for (auto& framebuffer : m_framebuffers)
    {
        vkDestroyFramebuffer(device, std::exchange(framebuffer, VK_NULL_HANDLE), nullptr);
    }
}

auto forward_shading_pass::prepare(uint32_t const t_frame_slot, VkBuffer t_instance_buffer, VkBuffer t_light_buffer) -> void
{
    auto& mesh_cache         = mesh_cache::get();
    auto* indirect_buffer    = mesh_cache.get_indirect_command_buffer_by_frame_slot(t_frame_slot);
    auto* mesh_bounds_buffer = mesh_cache.get_mesh_bounds_buffer();

    m_desc_pool.update_buffers(kSet0, t_frame_slot, {{.binding = kBindingSsboLightInstances.binding, .buffer = t_light_buffer}});

    m_desc_pool.update_buffers(
        kSet1, t_frame_slot,
        {
            {
                .binding = kBindingSsboMeshInstance.binding,
                .buffer  = t_instance_buffer,
            },
            {
                .binding = kBindingSsboIndirectCommands.binding,
                .buffer  = indirect_buffer,
            },
            {
                .binding = kBindingSsboMeshBounds.binding,
                .buffer  = mesh_bounds_buffer,
                .range   = mesh_cache.get_mesh_bounds_buffer_size(),
            },
        });

    auto& dependencies = m_compute_dependencies[t_frame_slot];
    dependencies.before_dispatch.update_buffer(kIndirectBarrierIndex, indirect_buffer);
    dependencies.before_dispatch.update_buffer(kInstanceBarrierIndex, t_instance_buffer);
    dependencies.before_dispatch.update_buffer(kMeshBoundsBarrierIndex, mesh_bounds_buffer);
    dependencies.after_dispatch.update_buffer(kIndirectBarrierIndex, indirect_buffer);
}

auto forward_shading_pass::record(inputs const& t_inputs) -> int32_t
{
    POLOS_PROFILE_ZONE("Record forward shading");
    VkFramebuffer fbuf = m_framebuffers[t_inputs.frame_slot];

    std::array<VkDescriptorSet, 4U> const graphics_sets{
        m_desc_pool.get_set_handle(kSet0, t_inputs.frame_slot),
        m_desc_pool.get_set_handle(kSet1, t_inputs.frame_slot),
        m_desc_pool.get_set_handle(kSet2, t_inputs.frame_slot),
        texture_cache::get().get_bindless_descriptor_set(),
    };
    auto const compute_sets = std::span{graphics_sets}.first<3U>();

    mesh_cache::get().flush_mesh_uses(t_inputs.frame_slot);

    VkBuffer       indirect_buffer = mesh_cache::get().get_indirect_command_buffer_by_frame_slot(t_inputs.frame_slot);
    uint32_t const mesh_count      = mesh_cache::get().get_mesh_count();
    bool const     has_work        = mesh_count > 0U && t_inputs.slot_count > 1U;

    auto& cmd_buf = t_inputs.cmd_buf;

    POLOS_PROFILE_PLOT("Compute entity slots", static_cast<std::int64_t>(t_inputs.slot_count));
    POLOS_PROFILE_PLOT("Indirect draw commands", static_cast<std::int64_t>(mesh_count));
    if (has_work)
    {
        POLOS_PROFILE_ZONE("Record compute dispatch");
        POLOS_PROFILE_GPU_ZONE(cmd_buf.get_handle(), "GPU instance transform compute");
        auto const& dependencies = m_compute_dependencies[t_inputs.frame_slot];
        cmd_buf.pipeline_barrier2(dependencies.before_dispatch);

        cmd_buf.bind_pipeline(VK_PIPELINE_BIND_POINT_COMPUTE, m_compute_main_pipeline.pipeline);
        cmd_buf.bind_descriptor_sets(VK_PIPELINE_BIND_POINT_COMPUTE, m_compute_main_pipeline.layout, 0U, compute_sets);

        // NOLINTNEXTLINE
        compute_cull_pc const pc{.data = {.slot_count = t_inputs.slot_count}};
        cmd_buf.push_constants(m_compute_main_pipeline.layout, VK_SHADER_STAGE_COMPUTE_BIT, 0U, std::as_bytes(std::span{&pc, 1U}));

        uint32_t const group_count_x = (t_inputs.slot_count + kComputeWorkgroupSize - 1U) / kComputeWorkgroupSize;
        cmd_buf.dispatch(group_count_x, 1U, 1U);

        cmd_buf.pipeline_barrier2(dependencies.after_dispatch);
    }

    std::array<VkClearValue, 2U> const clear_values{
        common::kClearValue,
        VkClearValue{
            .depthStencil = {.depth = 1.0F, .stencil = 0U},
        },
    };

    int32_t draw_calls{0};

    POLOS_PROFILE_ZONE("Record indexed indirect draw pass");
    POLOS_PROFILE_GPU_ZONE(cmd_buf.get_handle(), "GPU indexed indirect draw pass");

    cmd_buf.begin_render_pass(m_render_pass, fbuf, t_inputs.render_area, clear_values);
    cmd_buf.set_scissor(t_inputs.scissor);
    cmd_buf.set_viewport(t_inputs.viewport);

    if (has_work)
    {
        cmd_buf.bind_pipeline(VK_PIPELINE_BIND_POINT_GRAPHICS, m_pbr_pipeline.pipeline);

        cmd_buf.push_constants(m_pbr_pipeline.layout, VK_SHADER_STAGE_FRAGMENT_BIT, 0U, std::as_bytes(std::span{&t_inputs.light_info, 1U}));
        cmd_buf.bind_descriptor_sets(VK_PIPELINE_BIND_POINT_GRAPHICS, m_pbr_pipeline.layout, 0U, graphics_sets);

        VkDeviceSize const offset{0U};
        VkBuffer           vert_buf = mesh_cache::get().get_vertex_buffer();
        VkBuffer           ind_buf  = mesh_cache::get().get_index_buffer();
        cmd_buf.bind_vertex_buffer(vert_buf, offset);
        cmd_buf.bind_index_buffer(ind_buf, 0ULL, VK_INDEX_TYPE_UINT32);
        cmd_buf.draw_indexed_indirect(indirect_buffer, offset, mesh_count, sizeof(VkDrawIndexedIndirectCommand));
        ++draw_calls;
    }

    cmd_buf.end_render_pass();

    return draw_calls;
}
}// namespace polos::rendering
