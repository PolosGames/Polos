///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_PLATFORM_EVENTS_WINDOW_FOCUS_HPP
#define POLOS_PLATFORM_EVENTS_WINDOW_FOCUS_HPP

#include "polos/communication/event.hpp"

namespace polos::platform
{

struct window_focus final : communication::base_event
{
    DECLARE_POLOS_EVENT(window_focus);

    explicit window_focus(std::int32_t t_is_focused)
        : is_focused{t_is_focused}
    {}

    std::int32_t is_focused{0U};
};

}// namespace polos::platform

DEFINE_EVENT_LOG_FORMAT(::polos::platform::window_focus, "Is Window Focused: {}", t_event.is_focused);

#endif// POLOS_PLATFORM_EVENTS_WINDOW_FOCUS_HPP
