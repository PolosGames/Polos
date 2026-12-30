//
// Copyright (c) 2025 Kayra Urfali
// Permission is hereby granted under the MIT License - see LICENSE for details.
//

#include "polos/logging/log_macros.hpp"
#include "polos/rendering/rendering_api.hpp"
#include "polos/rendering/vk/render_context.hpp"
#include "polos/utils/assert.hpp"

namespace polos::rendering
{

rendering_api* rendering_api::s_instance{nullptr};

auto rendering_api::get() -> rendering_api&
{
    return *s_instance;
}

rendering_api::rendering_api(platform::i_window_surface& t_surface)
    : m_window_surface{&t_surface}
{
    s_instance = this;

    create_render_context_();
}

rendering_api::~rendering_api()
{
    s_instance = nullptr;
}

auto rendering_api::shutdown() -> void
{
    m_debug_draw_queue.clear();
    if (auto const result = m_render_context->shutdown(); !result.has_value())
    {
        LogWarn("{}", result.error());
    }
}

auto rendering_api::begin_frame() -> command_buffer*
{
    if (nullptr == m_render_context)
    {
        m_debug_draw_queue.clear();
        return nullptr;
    }
    auto* cmd_buf = m_render_context->begin_frame();
    if (cmd_buf == nullptr)
    {
        m_debug_draw_queue.clear();
    }
    return cmd_buf;
}

auto rendering_api::end_frame() -> void
{
    if (nullptr != m_render_context)
    {
        m_last_statistics = m_render_context->end_frame();
    }
    m_debug_draw_queue.clear();
}

auto rendering_api::get_last_frame_statistics() -> frame_statistics const&
{
    return m_last_statistics;
}

auto rendering_api::get_debug_draw_queue() -> debug_draw_queue&
{
    return m_debug_draw_queue;
}

void rendering_api::create_render_context_()
{
    if (nullptr != m_render_context)
    {
        std::ignore = m_render_context->shutdown();
        m_render_context.reset();
    }

    m_render_context = std::make_shared<render_context>();

    auto result = m_render_context->initialize(*m_window_surface);
    PL_ASSERT(result.has_value(), "Could not initialize the Vulkan render context: {}", result.error().message());
}

}// namespace polos::rendering
