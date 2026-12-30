///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/rendering/vk/graphics_pipeline_builder.hpp"

#include "polos/logging/log_macros.hpp"
#include "polos/rendering/resources/shader.hpp"
#include "polos/rendering/vk/vulkan_device.hpp"
#include "polos/rendering/vk/vulkan_utils.hpp"

#include <utility>

namespace polos::rendering
{

void graphics_pipeline_builder::set_name(utils::string_id const t_name)
{
    m_name = t_name;
}

void graphics_pipeline_builder::add_shader(std::shared_ptr<shader const> t_shader)
{
    m_shaders.push_back(std::move(t_shader));
}

void graphics_pipeline_builder::set_vertex_input(vertex_input_description t_input)
{
    m_vertex_input = std::move(t_input);
}

void graphics_pipeline_builder::set_topology(VkPrimitiveTopology const t_topology)
{
    m_topology = t_topology;
}

void graphics_pipeline_builder::set_rasterization(
    VkPolygonMode const   t_polygon_mode,
    VkCullModeFlags const t_cull_mode,
    VkFrontFace const     t_front_face,
    VkBool32 const        t_depth_bias_enable)
{
    m_polygon_mode      = t_polygon_mode;
    m_cull_mode         = t_cull_mode;
    m_front_face        = t_front_face;
    m_depth_bias_enable = t_depth_bias_enable;
}

void graphics_pipeline_builder::set_multisampling(VkSampleCountFlagBits const t_samples)
{
    m_multisampling = t_samples;
}

void graphics_pipeline_builder::set_depth_state(VkBool32 const t_test, VkBool32 const t_write, VkCompareOp const t_compare_op)
{
    m_depth_test_enable  = t_test;
    m_depth_write_enable = t_write;
    m_depth_compare_op   = t_compare_op;
}

void graphics_pipeline_builder::add_color_attachment(VkPipelineColorBlendAttachmentState const t_attachment)
{
    m_color_blend_attachments.push_back(t_attachment);
}

void graphics_pipeline_builder::set_dynamic_states(std::span<VkDynamicState const> const t_states)
{
    m_dynamic_states.assign(t_states.begin(), t_states.end());
}

void graphics_pipeline_builder::set_viewport(VkViewport const t_viewport, VkRect2D const t_scissor)
{
    m_viewport = t_viewport;
    m_scissor  = t_scissor;
}

void graphics_pipeline_builder::set_render_pass(VkRenderPass t_render_pass, std::uint32_t const t_subpass)
{
    m_render_pass = t_render_pass;
    m_subpass     = t_subpass;
}

void graphics_pipeline_builder::add_descriptor_set_layout(VkDescriptorSetLayout t_layout)
{
    m_descriptor_set_layouts.push_back(t_layout);
}

void graphics_pipeline_builder::add_push_constant_range(VkPushConstantRange const t_range)
{
    m_push_constant_ranges.push_back(t_range);
}

auto graphics_pipeline_builder::finalize() const -> vulkan_pipeline
{
    std::vector<VkPipelineShaderStageCreateInfo> shader_stages;
    shader_stages.reserve(m_shaders.size());

    for (auto const& shader : m_shaders)
    {
        if (shader == nullptr)
        {
            LogError("Missing graphics shader for pipeline {}.", m_name);
            return {};
        }

        shader_stages.push_back({
            .sType               = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .pNext               = nullptr,
            .flags               = 0U,
            .stage               = static_cast<VkShaderStageFlagBits>(shader->stage),
            .module              = shader->module,
            .pName               = "main",
            .pSpecializationInfo = nullptr,
        });
    }

    VkPipelineVertexInputStateCreateInfo vertex_input{
        .sType                           = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
        .pNext                           = nullptr,
        .flags                           = 0U,
        .vertexBindingDescriptionCount   = 0U,
        .pVertexBindingDescriptions      = nullptr,
        .vertexAttributeDescriptionCount = 0U,
        .pVertexAttributeDescriptions    = nullptr,
    };
    if (m_vertex_input.has_value())
    {
        vertex_input.vertexBindingDescriptionCount   = to_vk_size(m_vertex_input->bindings.size());
        vertex_input.pVertexBindingDescriptions      = m_vertex_input->bindings.data();
        vertex_input.vertexAttributeDescriptionCount = to_vk_size(m_vertex_input->attributes.size());
        vertex_input.pVertexAttributeDescriptions    = m_vertex_input->attributes.data();
    }

    VkPipelineInputAssemblyStateCreateInfo const input_assembly{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
        .pNext                  = nullptr,
        .flags                  = 0U,
        .topology               = m_topology,
        .primitiveRestartEnable = VK_FALSE,
    };

    VkPipelineViewportStateCreateInfo const viewport_state{
        .sType         = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
        .pNext         = nullptr,
        .flags         = 0U,
        .viewportCount = 1U,
        .pViewports    = &m_viewport,
        .scissorCount  = 1U,
        .pScissors     = &m_scissor,
    };

    VkPipelineRasterizationStateCreateInfo const rasterizer{
        .sType                   = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
        .pNext                   = nullptr,
        .flags                   = 0U,
        .depthClampEnable        = VK_FALSE,
        .rasterizerDiscardEnable = VK_FALSE,
        .polygonMode             = m_polygon_mode,
        .cullMode                = m_cull_mode,
        .frontFace               = m_front_face,
        .depthBiasEnable         = m_depth_bias_enable,
        .depthBiasConstantFactor = 0.0F,
        .depthBiasClamp          = 0.0F,
        .depthBiasSlopeFactor    = 0.0F,
        .lineWidth               = 1.0F,
    };

    VkPipelineMultisampleStateCreateInfo const multisampling{
        .sType                 = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
        .pNext                 = nullptr,
        .flags                 = 0U,
        .rasterizationSamples  = m_multisampling,
        .sampleShadingEnable   = VK_FALSE,
        .minSampleShading      = 1.0F,
        .pSampleMask           = nullptr,
        .alphaToCoverageEnable = VK_FALSE,
        .alphaToOneEnable      = VK_FALSE,
    };

    VkPipelineDepthStencilStateCreateInfo const depth_stencil{
        .sType                 = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
        .pNext                 = nullptr,
        .flags                 = 0U,
        .depthTestEnable       = m_depth_test_enable,
        .depthWriteEnable      = m_depth_write_enable,
        .depthCompareOp        = m_depth_compare_op,
        .depthBoundsTestEnable = VK_FALSE,
        .stencilTestEnable     = VK_FALSE,
        .front                 = {},
        .back                  = {},
        .minDepthBounds        = 0.0F,
        .maxDepthBounds        = 1.0F,
    };

    VkPipelineColorBlendStateCreateInfo const color_blend{
        .sType           = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
        .pNext           = nullptr,
        .flags           = 0U,
        .logicOpEnable   = VK_FALSE,
        .logicOp         = VK_LOGIC_OP_NO_OP,
        .attachmentCount = to_vk_size(m_color_blend_attachments.size()),
        .pAttachments    = m_color_blend_attachments.data(),
        .blendConstants  = {0.0F, 0.0F, 0.0F, 0.0F},
    };

    VkPipelineDynamicStateCreateInfo const dynamic_state{
        .sType             = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
        .pNext             = nullptr,
        .flags             = 0U,
        .dynamicStateCount = to_vk_size(m_dynamic_states.size()),
        .pDynamicStates    = m_dynamic_states.data(),
    };

    VkPipelineLayoutCreateInfo const layout_info{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .pNext                  = nullptr,
        .flags                  = 0U,
        .setLayoutCount         = to_vk_size(m_descriptor_set_layouts.size()),
        .pSetLayouts            = m_descriptor_set_layouts.data(),
        .pushConstantRangeCount = to_vk_size(m_push_constant_ranges.size()),
        .pPushConstantRanges    = m_push_constant_ranges.data(),
    };

    VkDevice        device = vulkan_device::get().logi_device;
    vulkan_pipeline result;

    if (vkCreatePipelineLayout(device, &layout_info, nullptr, &result.layout) != VK_SUCCESS)
    {
        LogError("Failed to create a pipeline layout for pipeline {}.", m_name);
        return {};
    }

    VkGraphicsPipelineCreateInfo const pipeline_info{
        .sType               = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .pNext               = nullptr,
        .flags               = 0U,
        .stageCount          = to_vk_size(shader_stages.size()),
        .pStages             = shader_stages.data(),
        .pVertexInputState   = &vertex_input,
        .pInputAssemblyState = &input_assembly,
        .pTessellationState  = nullptr,
        .pViewportState      = &viewport_state,
        .pRasterizationState = &rasterizer,
        .pMultisampleState   = &multisampling,
        .pDepthStencilState  = &depth_stencil,
        .pColorBlendState    = &color_blend,
        .pDynamicState       = &dynamic_state,
        .layout              = result.layout,
        .renderPass          = m_render_pass,
        .subpass             = m_subpass,
        .basePipelineHandle  = VK_NULL_HANDLE,
        .basePipelineIndex   = 0U,
    };

    if (vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1U, &pipeline_info, nullptr, &result.pipeline) != VK_SUCCESS)
    {
        LogError("Failed to create graphics pipeline {}.", m_name);
        vulkan_pipeline::reset(result);
        return {};
    }

    return result;
}

}// namespace polos::rendering
