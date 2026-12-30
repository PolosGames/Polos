///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_RENDERING_API_HPP
#define POLOS_RENDERING_RENDERING_API_HPP

#include "polos/platform/i_window_surface.hpp"
#include "polos/polos_api.hpp"
#include "polos/rendering/debug_draw.hpp"
#include "polos/rendering/frame_statistics.hpp"

#include <memory>

namespace polos::core
{
class engine;
};// namespace polos::core

namespace polos::rendering
{

class command_buffer;

class i_render_context;

class POLOS_API rendering_api
{
public:
    [[nodiscard]] static auto get() -> rendering_api&;

    explicit rendering_api(platform::i_window_surface& t_surface);
    ~rendering_api();

    rendering_api(rendering_api const&)            = delete;
    rendering_api(rendering_api&&)                 = delete;
    rendering_api& operator=(rendering_api const&) = delete;
    rendering_api& operator=(rendering_api&&)      = delete;

    auto shutdown() -> void;

    auto begin_frame() -> command_buffer*;
    auto end_frame() -> void;

    auto               get_last_frame_statistics() -> frame_statistics const&;
    [[nodiscard]] auto get_debug_draw_queue() -> debug_draw_queue&;
private:
    static rendering_api* s_instance;

    void create_render_context_();
    void init_vulkan_();

    platform::i_window_surface* m_window_surface{nullptr};

    frame_statistics                  m_last_statistics{};
    std::shared_ptr<i_render_context> m_render_context;
    debug_draw_queue                  m_debug_draw_queue;
};

}// namespace polos::rendering

#endif// POLOS_RENDERING_RENDERING_API_HPP
