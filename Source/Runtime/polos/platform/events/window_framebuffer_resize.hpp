///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_PLATFORM_EVENTS_WINDOW_FRAMEBUFFER_RESIZE_HPP
#define POLOS_PLATFORM_EVENTS_WINDOW_FRAMEBUFFER_RESIZE_HPP

#include "polos/communication/event.hpp"

namespace polos::platform
{

struct window_framebuffer_resize final : communication::base_event
{
    DECLARE_POLOS_EVENT(window_framebuffer_resize);

    explicit window_framebuffer_resize(std::int32_t t_width, std::int32_t t_height)
        : width{t_width},
          height{t_height}
    {}

    std::int32_t width{0U};
    std::int32_t height{0U};
};

}// namespace polos::platform

DEFINE_EVENT_LOG_FORMAT(::polos::platform::window_framebuffer_resize, "New Framebuffer dimensions: {}, {}", t_event.width, t_event.height);

#endif// POLOS_PLATFORM_EVENTS_WINDOW_FRAMEBUFFER_RESIZE_HPP
