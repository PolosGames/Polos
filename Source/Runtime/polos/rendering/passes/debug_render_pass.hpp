///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_DEBUG_RENDER_PASS_HPP
#define POLOS_RENDERING_DEBUG_RENDER_PASS_HPP

#include "polos/rendering/debug_draw.hpp"
#include "polos/rendering/resources/buffer.hpp"
#include "polos/rendering/resources/shader.hpp"
#include "polos/rendering/settings.hpp"
#include "polos/rendering/vk/descriptor_pool.hpp"
#include "polos/rendering/vk/vulkan_pipeline.hpp"
#include "polos/rendering/vk/vulkan_render_pass.hpp"

#include <array>
#include <memory>
#include <span>

namespace polos::rendering
{
class command_buffer;
struct frame_targets;

class debug_render_pass
{
public:
    struct inputs
    {
        uint32_t          frame_slot;
        command_buffer&   cmd_buf;
        VkRect2D const&   render_area;
        VkRect2D const&   scissor;
        VkViewport const& viewport;
    };

    debug_render_pass(std::shared_ptr<shader const> t_vertex_shader, std::shared_ptr<shader const> t_fragment_shader, std::span<buffer*> t_camera_uniforms);
    ~debug_render_pass();

    auto create_framebuffers(std::span<frame_targets const> t_targets, VkExtent2D const& t_extent) -> void;
    auto release_framebuffers() -> void;

    auto prepare(uint32_t t_frame_slot, debug_draw_queue const& t_queue) -> void;
    auto record(inputs const& t_inputs) -> int32_t;
private:
    vulkan_render_pass                                      m_render_pass;
    std::array<VkFramebuffer, settings::kMaxFramesInFlight> m_framebuffers{};

    vulkan_pipeline m_debug_pipeline;
    descriptor_pool m_desc_pool;

    struct wire_mesh
    {
        std::unique_ptr<buffer> vertices;
        std::unique_ptr<buffer> indices;
        uint32_t                index_count{0U};
    };

    struct instance_batch
    {
        std::unique_ptr<buffer> buffer;
        uint32_t                count{0U};
    };

    std::array<wire_mesh, kDebugPrimitiveCount>                                                m_meshes;
    std::array<std::array<instance_batch, kDebugPrimitiveCount>, settings::kMaxFramesInFlight> m_instance_batches;
};
}// namespace polos::rendering

#endif// POLOS_RENDERING_DEBUG_RENDER_PASS_HPP
