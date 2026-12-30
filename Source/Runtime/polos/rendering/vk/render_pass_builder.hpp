///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_VK_RENDER_PASS_BUILDER_HPP
#define POLOS_RENDERING_VK_RENDER_PASS_BUILDER_HPP

#include "polos/polos_api.hpp"
#include "polos/rendering/vk/vulkan_render_pass.hpp"

#include <cstdint>
#include <deque>
#include <optional>
#include <vector>

namespace polos::rendering
{

struct attachment_description
{
    VkFormat              format{VK_FORMAT_UNDEFINED};
    VkSampleCountFlagBits samples{VK_SAMPLE_COUNT_1_BIT};
    VkAttachmentLoadOp    load_op{VK_ATTACHMENT_LOAD_OP_DONT_CARE};
    VkAttachmentStoreOp   store_op{VK_ATTACHMENT_STORE_OP_DONT_CARE};
    VkAttachmentLoadOp    stencil_load_op{VK_ATTACHMENT_LOAD_OP_DONT_CARE};
    VkAttachmentStoreOp   stencil_store_op{VK_ATTACHMENT_STORE_OP_DONT_CARE};
    VkImageLayout         initial_layout{VK_IMAGE_LAYOUT_UNDEFINED};
    VkImageLayout         final_layout{VK_IMAGE_LAYOUT_UNDEFINED};
};

struct attachment_reference
{
    std::uint32_t      attachment{VK_ATTACHMENT_UNUSED};
    VkImageLayout      layout{VK_IMAGE_LAYOUT_UNDEFINED};
    VkImageAspectFlags aspect_mask{0U};
};

struct subpass_dependency
{
    std::uint32_t         src_subpass{VK_SUBPASS_EXTERNAL};
    std::uint32_t         dst_subpass{VK_SUBPASS_EXTERNAL};
    VkPipelineStageFlags2 src_stage_mask{0U};
    VkAccessFlags2        src_access_mask{0U};
    VkPipelineStageFlags2 dst_stage_mask{0U};
    VkAccessFlags2        dst_access_mask{0U};
    VkDependencyFlags     dependency_flags{0U};
};

class POLOS_API render_pass_builder
{
public:
    class POLOS_API subpass_definition
    {
    public:
        auto add_input_reference(attachment_reference t_reference) -> subpass_definition&;
        auto add_color_reference(attachment_reference t_reference) -> subpass_definition&;
        auto add_depth_reference(attachment_reference t_reference) -> subpass_definition&;
        auto add_dependency(subpass_dependency t_dependency) -> subpass_definition&;
    private:
        friend class render_pass_builder;

        std::vector<VkAttachmentReference2>   m_input_references;
        std::vector<VkAttachmentReference2>   m_color_references;
        std::optional<VkAttachmentReference2> m_depth_reference;
        std::vector<subpass_dependency>       m_dependencies;
    };

    auto add_attachment(attachment_description t_attachment) -> render_pass_builder&;
    auto add_subpass() -> subpass_definition&;

    [[nodiscard]] auto finalize() const -> vulkan_render_pass;
private:
    std::vector<VkAttachmentDescription2> m_attachments;
    std::deque<subpass_definition>        m_subpasses;
};

}// namespace polos::rendering

#endif// POLOS_RENDERING_VK_RENDER_PASS_BUILDER_HPP
