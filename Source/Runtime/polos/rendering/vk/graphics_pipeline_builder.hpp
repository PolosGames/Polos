///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_GRAPHICS_PIPELINE_BUILDER_HPP
#define POLOS_RENDERING_GRAPHICS_PIPELINE_BUILDER_HPP

#include "polos/polos_api.hpp"
#include "polos/rendering/vertex/vertex_input_description.hpp"
#include "polos/rendering/vk/vulkan_pipeline.hpp"
#include "polos/utils/string_id.hpp"

#include <vulkan/vulkan.h>

#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <vector>

namespace polos::rendering
{

struct shader;

class POLOS_API graphics_pipeline_builder
{
public:
    graphics_pipeline_builder()                                 = default;
    graphics_pipeline_builder(graphics_pipeline_builder const&) = delete;
    graphics_pipeline_builder(graphics_pipeline_builder&&)      = default;
    ~graphics_pipeline_builder()                                = default;

    auto operator=(graphics_pipeline_builder const&) -> graphics_pipeline_builder& = delete;
    auto operator=(graphics_pipeline_builder&&) -> graphics_pipeline_builder&      = default;

    void set_name(utils::string_id t_name);
    void add_shader(std::shared_ptr<shader const> t_shader);
    void set_vertex_input(vertex_input_description t_input);
    void set_topology(VkPrimitiveTopology t_topology);
    void set_rasterization(VkPolygonMode t_polygon_mode, VkCullModeFlags t_cull_mode, VkFrontFace t_front_face, VkBool32 t_depth_bias_enable = VK_FALSE);
    void set_multisampling(VkSampleCountFlagBits t_samples);
    void set_depth_state(VkBool32 t_test, VkBool32 t_write, VkCompareOp t_compare_op);
    void add_color_attachment(VkPipelineColorBlendAttachmentState t_attachment);
    void set_dynamic_states(std::span<VkDynamicState const> t_states);
    void set_viewport(VkViewport t_viewport, VkRect2D t_scissor);
    void set_render_pass(VkRenderPass t_render_pass, std::uint32_t t_subpass = 0U);
    void add_descriptor_set_layout(VkDescriptorSetLayout t_layout);
    void add_push_constant_range(VkPushConstantRange t_range);

    [[nodiscard]] auto finalize() const -> vulkan_pipeline;
private:
    utils::string_id m_name{0};

    std::vector<std::shared_ptr<shader const>> m_shaders;

    VkPrimitiveTopology                     m_topology{VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
    std::optional<vertex_input_description> m_vertex_input;

    VkPolygonMode   m_polygon_mode{VK_POLYGON_MODE_FILL};
    VkCullModeFlags m_cull_mode{VK_CULL_MODE_BACK_BIT};
    VkFrontFace     m_front_face{VK_FRONT_FACE_CLOCKWISE};
    VkBool32        m_depth_bias_enable{VK_FALSE};

    VkSampleCountFlagBits m_multisampling{VK_SAMPLE_COUNT_1_BIT};

    VkBool32    m_depth_test_enable{VK_TRUE};
    VkBool32    m_depth_write_enable{VK_TRUE};
    VkCompareOp m_depth_compare_op{VK_COMPARE_OP_LESS};

    std::vector<VkPipelineColorBlendAttachmentState> m_color_blend_attachments;

    std::vector<VkDynamicState> m_dynamic_states{VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkViewport                  m_viewport{.x = 0.0F, .y = 0.0F, .width = 1.0F, .height = 1.0F, .minDepth = 0.0F, .maxDepth = 1.0F};
    VkRect2D                    m_scissor{.offset = {.x = 0, .y = 0}, .extent = {.width = 1U, .height = 1U}};

    VkRenderPass  m_render_pass{VK_NULL_HANDLE};
    std::uint32_t m_subpass{0U};

    std::vector<VkDescriptorSetLayout> m_descriptor_set_layouts;
    std::vector<VkPushConstantRange>   m_push_constant_ranges;
};

}// namespace polos::rendering

#endif
