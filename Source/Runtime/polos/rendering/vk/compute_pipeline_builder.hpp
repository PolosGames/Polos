///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_COMPUTE_PIPELINE_BUILDER_HPP
#define POLOS_RENDERING_COMPUTE_PIPELINE_BUILDER_HPP

#include "polos/polos_api.hpp"
#include "polos/rendering/vk/vulkan_pipeline.hpp"

#include <vulkan/vulkan.h>

#include <cstddef>
#include <memory>
#include <span>
#include <vector>

namespace polos::rendering
{

struct shader;

class POLOS_API compute_pipeline_builder
{
public:
    compute_pipeline_builder()                                = default;
    compute_pipeline_builder(compute_pipeline_builder const&) = delete;
    compute_pipeline_builder(compute_pipeline_builder&&)      = default;
    ~compute_pipeline_builder()                               = default;

    auto operator=(compute_pipeline_builder const&) -> compute_pipeline_builder& = delete;
    auto operator=(compute_pipeline_builder&&) -> compute_pipeline_builder&      = default;

    void set_shader(std::shared_ptr<shader const> t_shader);
    void set_flags(VkPipelineCreateFlags t_flags);
    void add_descriptor_set_layout(VkDescriptorSetLayout t_layout);
    void add_push_constant_range(VkPushConstantRange t_range);
    void set_specialization_constants(std::span<VkSpecializationMapEntry const> t_entries, std::span<std::byte const> t_data);

    [[nodiscard]] auto finalize() const -> vulkan_pipeline;
private:
    std::shared_ptr<shader const>         m_shader;
    VkPipelineCreateFlags                 m_flags{0U};
    std::vector<VkDescriptorSetLayout>    m_layouts;
    std::vector<VkPushConstantRange>      m_push_constants;
    std::vector<VkSpecializationMapEntry> m_specialization_entries;
    std::vector<std::byte>                m_specialization_data;
};

}// namespace polos::rendering

#endif
