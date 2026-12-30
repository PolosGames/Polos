///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/rendering/vk/render_pass_builder.hpp"

#include "polos/logging/log_macros.hpp"
#include "polos/rendering/vk/vulkan_device.hpp"
#include "polos/rendering/vk/vulkan_utils.hpp"

namespace polos::rendering
{

namespace
{

auto to_vulkan_reference(attachment_reference const& t_reference) -> VkAttachmentReference2
{
    return {
        .sType      = VK_STRUCTURE_TYPE_ATTACHMENT_REFERENCE_2,
        .pNext      = nullptr,
        .attachment = t_reference.attachment,
        .layout     = t_reference.layout,
        .aspectMask = t_reference.aspect_mask,
    };
}

}// namespace

auto render_pass_builder::subpass_definition::add_input_reference(attachment_reference const t_reference) -> subpass_definition&
{
    m_input_references.push_back(to_vulkan_reference(t_reference));
    return *this;
}

auto render_pass_builder::subpass_definition::add_color_reference(attachment_reference const t_reference) -> subpass_definition&
{
    m_color_references.push_back(to_vulkan_reference(t_reference));
    return *this;
}

auto render_pass_builder::subpass_definition::add_depth_reference(attachment_reference const t_reference) -> subpass_definition&
{
    m_depth_reference = to_vulkan_reference(t_reference);
    return *this;
}

auto render_pass_builder::subpass_definition::add_dependency(subpass_dependency const t_dependency) -> subpass_definition&
{
    m_dependencies.push_back(t_dependency);
    return *this;
}

auto render_pass_builder::add_attachment(attachment_description const t_attachment) -> render_pass_builder&
{
    m_attachments.push_back({
        .sType          = VK_STRUCTURE_TYPE_ATTACHMENT_DESCRIPTION_2,
        .pNext          = nullptr,
        .flags          = 0U,
        .format         = t_attachment.format,
        .samples        = t_attachment.samples,
        .loadOp         = t_attachment.load_op,
        .storeOp        = t_attachment.store_op,
        .stencilLoadOp  = t_attachment.stencil_load_op,
        .stencilStoreOp = t_attachment.stencil_store_op,
        .initialLayout  = t_attachment.initial_layout,
        .finalLayout    = t_attachment.final_layout,
    });
    return *this;
}

auto render_pass_builder::add_subpass() -> subpass_definition&
{
    return m_subpasses.emplace_back();
}

auto render_pass_builder::finalize() const -> vulkan_render_pass
{
    std::deque<VkMemoryBarrier2>       barriers;
    std::vector<VkSubpassDescription2> subpasses;
    std::vector<VkSubpassDependency2>  dependencies;
    subpasses.reserve(m_subpasses.size());

    for (auto const& subpass : m_subpasses)
    {
        subpasses.push_back({
            .sType                   = VK_STRUCTURE_TYPE_SUBPASS_DESCRIPTION_2,
            .pNext                   = nullptr,
            .flags                   = 0U,
            .pipelineBindPoint       = VK_PIPELINE_BIND_POINT_GRAPHICS,
            .viewMask                = 0U,
            .inputAttachmentCount    = to_vk_size(subpass.m_input_references.size()),
            .pInputAttachments       = subpass.m_input_references.data(),
            .colorAttachmentCount    = to_vk_size(subpass.m_color_references.size()),
            .pColorAttachments       = subpass.m_color_references.data(),
            .pResolveAttachments     = nullptr,
            .pDepthStencilAttachment = subpass.m_depth_reference ? &*subpass.m_depth_reference : nullptr,
            .preserveAttachmentCount = 0U,
            .pPreserveAttachments    = nullptr,
        });

        for (auto const& dependency : subpass.m_dependencies)
        {
            auto& barrier = barriers.emplace_back(
                VkMemoryBarrier2{
                    .sType         = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2,
                    .pNext         = nullptr,
                    .srcStageMask  = dependency.src_stage_mask,
                    .srcAccessMask = dependency.src_access_mask,
                    .dstStageMask  = dependency.dst_stage_mask,
                    .dstAccessMask = dependency.dst_access_mask,
                });

            dependencies.push_back({
                .sType           = VK_STRUCTURE_TYPE_SUBPASS_DEPENDENCY_2,
                .pNext           = &barrier,
                .srcSubpass      = dependency.src_subpass,
                .dstSubpass      = dependency.dst_subpass,
                .srcStageMask    = 0U,
                .dstStageMask    = 0U,
                .srcAccessMask   = 0U,
                .dstAccessMask   = 0U,
                .dependencyFlags = dependency.dependency_flags,
                .viewOffset      = 0,
            });
        }
    }

    VkRenderPassCreateInfo2 const create_info{
        .sType                   = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO_2,
        .pNext                   = nullptr,
        .flags                   = 0U,
        .attachmentCount         = to_vk_size(m_attachments.size()),
        .pAttachments            = m_attachments.data(),
        .subpassCount            = to_vk_size(subpasses.size()),
        .pSubpasses              = subpasses.data(),
        .dependencyCount         = to_vk_size(dependencies.size()),
        .pDependencies           = dependencies.data(),
        .correlatedViewMaskCount = 0U,
        .pCorrelatedViewMasks    = nullptr,
    };

    VkDevice     device = vulkan_device::get().logi_device;
    VkRenderPass handle{VK_NULL_HANDLE};

    if (vkCreateRenderPass2(device, &create_info, nullptr, &handle) != VK_SUCCESS)
    {
        LogError("Failed to create render pass.");
        return {};
    }

    return {device, handle};
}

}// namespace polos::rendering
