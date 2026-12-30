///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_PASSES_FORWARD_SHADING_PASS_HPP
#define POLOS_RENDERING_PASSES_FORWARD_SHADING_PASS_HPP

#include "polos/rendering/resources/buffer.hpp"
#include "polos/rendering/resources/image.hpp"
#include "polos/rendering/settings.hpp"
#include "polos/rendering/vk/dependency_info_builder.hpp"
#include "polos/rendering/vk/descriptor_pool.hpp"
#include "polos/rendering/vk/vulkan_pipeline.hpp"
#include "polos/rendering/vk/vulkan_render_pass.hpp"

#include <vulkan/vulkan.h>

#include <array>
#include <memory>
#include <span>

namespace polos::rendering
{
struct scene_light_info;
struct light_instance;
struct frame_targets;
struct shader;

class forward_shading_pass
{
public:
    struct inputs
    {
        uint32_t        frame_slot;
        command_buffer& cmd_buf;

        VkRect2D const&   render_area;
        VkExtent2D const& extent;
        VkRect2D const&   scissor;
        VkViewport const& viewport;

        uint32_t slot_count{0U};

        scene_light_info const& light_info;
    };

    forward_shading_pass(
        std::shared_ptr<shader const> t_vertex_shader,
        std::shared_ptr<shader const> t_fragment_shader,
        std::shared_ptr<shader const> t_main_comp_shader,
        std::span<buffer*>            t_camera_uniforms);
    ~forward_shading_pass();

    auto create_framebuffers(std::span<frame_targets const> t_targets, VkExtent2D const& t_sc_extent) -> void;
    auto release_framebuffers() -> void;

    auto prepare(uint32_t t_frame_slot, VkBuffer t_instance_buffer, VkBuffer t_light_buffer) -> void;
    auto record(inputs const& t_inputs) -> int32_t;
private:
    vulkan_render_pass                                      m_render_pass;
    std::array<VkFramebuffer, settings::kMaxFramesInFlight> m_framebuffers{};
    descriptor_pool                                         m_desc_pool;

    struct compute_dependencies
    {
        dependency_info before_dispatch;
        dependency_info after_dispatch;
    };

    std::array<compute_dependencies, settings::kMaxFramesInFlight> m_compute_dependencies;

    vulkan_pipeline m_compute_main_pipeline{};
    vulkan_pipeline m_pbr_pipeline{};

    std::unique_ptr<buffer> m_visible_matrix_indices_buffer;
    std::unique_ptr<buffer> m_world_matrices;
};
}// namespace polos::rendering

#endif// POLOS_RENDERING_PASSES_FORWARD_SHADING_PASS_HPP
