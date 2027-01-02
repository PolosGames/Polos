///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_RENDER_COMPOSITOR_HPP
#define POLOS_RENDERING_RENDER_COMPOSITOR_HPP

#include "polos/rendering/compositor/frame_targets.hpp"
#include "polos/rendering/passes/debug_render_pass.hpp"
#include "polos/rendering/passes/forward_shading_pass.hpp"
#include "polos/rendering/passes/ui_render_pass.hpp"
#include "polos/rendering/settings.hpp"
#include "polos/utils/error_code.hpp"

#include <vulkan/vulkan.h>

#include <array>
#include <cstdint>
#include <memory>
#include <vector>

namespace polos::scene
{
class scene;
}// namespace polos::scene

namespace polos::rendering
{

struct frame_data;
struct shader;
class render_context;
class buffer;

class render_compositor
{
public:
    struct creation_details
    {
    };

    render_compositor()  = default;
    ~render_compositor() = default;

    render_compositor(render_compositor const&);
    render_compositor(render_compositor&&);
    render_compositor& operator=(render_compositor const&);
    render_compositor& operator=(render_compositor&&);

    auto create(creation_details const& t_details) -> result<void>;
    auto destroy() -> void;
    auto recreate_targets() -> result<void>;

    auto prepare(frame_data const& t_frame_data) -> void;
    auto record(frame_data& t_frame_data) -> int32_t;
private:
    auto create_targets_() -> result<void>;
    auto release_targets_() -> void;
    auto create_color_target_() -> bool;
    auto create_depth_target_() -> bool;

    std::array<frame_targets, settings::kMaxFramesInFlight> m_frame_targets;
    std::shared_ptr<shader const>                           m_forward_vertex_shader;
    std::shared_ptr<shader const>                           m_forward_fragment_shader;
    std::shared_ptr<shader const>                           m_main_compute_shader;
    std::shared_ptr<shader const>                           m_debug_vertex_shader;
    std::shared_ptr<shader const>                           m_debug_fragment_shader;

    std::array<std::unique_ptr<buffer>, settings::kMaxFramesInFlight> m_camera_uniforms;
    std::array<scene::scene const*, settings::kMaxFramesInFlight>     m_uploaded_camera_scenes{};
    std::array<std::uint64_t, settings::kMaxFramesInFlight>           m_uploaded_camera_versions{};
    std::unique_ptr<buffer>                                           m_instance_buffer;
    std::array<std::unique_ptr<buffer>, settings::kMaxFramesInFlight> m_light_instances;

    std::unique_ptr<forward_shading_pass> m_forward_shading_pass;
    std::unique_ptr<debug_render_pass>    m_debug_render_pass;
    std::unique_ptr<ui_render_pass>       m_ui_render_pass;
};

}// namespace polos::rendering

#endif// POLOS_RENDERING_RENDER_COMPOSITOR_HPP
