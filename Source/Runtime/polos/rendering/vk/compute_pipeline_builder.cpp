///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/rendering/vk/compute_pipeline_builder.hpp"

#include "polos/logging/log_macros.hpp"
#include "polos/rendering/resources/shader.hpp"
#include "polos/rendering/vk/vulkan_device.hpp"
#include "polos/rendering/vk/vulkan_utils.hpp"

#include <utility>

namespace polos::rendering
{

void compute_pipeline_builder::set_shader(std::shared_ptr<shader const> t_shader)
{
    m_shader = std::move(t_shader);
}

void compute_pipeline_builder::set_flags(VkPipelineCreateFlags const t_flags)
{
    m_flags = t_flags;
}

void compute_pipeline_builder::add_descriptor_set_layout(VkDescriptorSetLayout t_layout)
{
    m_layouts.push_back(t_layout);
}

void compute_pipeline_builder::add_push_constant_range(VkPushConstantRange const t_range)
{
    m_push_constants.push_back(t_range);
}

void compute_pipeline_builder::set_specialization_constants(std::span<VkSpecializationMapEntry const> const t_entries, std::span<std::byte const> const t_data)
{
    m_specialization_entries.assign(t_entries.begin(), t_entries.end());
    m_specialization_data.assign(t_data.begin(), t_data.end());
}

auto compute_pipeline_builder::finalize() const -> vulkan_pipeline
{
    VkSpecializationInfo const specialization{
        .mapEntryCount = to_vk_size(m_specialization_entries.size()),
        .pMapEntries   = m_specialization_entries.data(),
        .dataSize      = m_specialization_data.size(),
        .pData         = m_specialization_data.data(),
    };

    if (m_shader == nullptr)
    {
        LogError("Missing compute shader.");
        return {};
    }

    VkPipelineShaderStageCreateInfo shader_stage{
        .sType               = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
        .pNext               = nullptr,
        .flags               = 0U,
        .stage               = VK_SHADER_STAGE_COMPUTE_BIT,
        .module              = m_shader->module,
        .pName               = "main",
        .pSpecializationInfo = m_specialization_entries.empty() ? nullptr : &specialization,
    };

    VkPipelineLayoutCreateInfo layout_info{
        .sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .pNext                  = nullptr,
        .flags                  = 0U,
        .setLayoutCount         = to_vk_size(m_layouts.size()),
        .pSetLayouts            = m_layouts.data(),
        .pushConstantRangeCount = to_vk_size(m_push_constants.size()),
        .pPushConstantRanges    = m_push_constants.data(),
    };

    VkDevice        device = vulkan_device::get().logi_device;
    vulkan_pipeline result;

    if (vkCreatePipelineLayout(device, &layout_info, nullptr, &result.layout) != VK_SUCCESS)
    {
        LogError("Failed to create compute pipeline layout.");
        return {};
    }

    VkComputePipelineCreateInfo pipeline_info{
        .sType              = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
        .pNext              = nullptr,
        .flags              = m_flags,
        .stage              = shader_stage,
        .layout             = result.layout,
        .basePipelineHandle = VK_NULL_HANDLE,
        .basePipelineIndex  = 0U,
    };

    if (vkCreateComputePipelines(device, VK_NULL_HANDLE, 1U, &pipeline_info, nullptr, &result.pipeline) != VK_SUCCESS)
    {
        LogError("Failed to create compute pipeline.");
        vulkan_pipeline::reset(result);
        return {};
    }

    return result;
}

}// namespace polos::rendering
