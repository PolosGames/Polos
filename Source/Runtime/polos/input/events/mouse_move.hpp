///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_INPUT_EVENTS_MOUSE_MOVE_HPP
#define POLOS_INPUT_EVENTS_MOUSE_MOVE_HPP

#include "polos/communication/event.hpp"

#include <cmath>

namespace polos::input
{

struct mouse_move final : communication::base_event
{
    DECLARE_POLOS_EVENT(mouse_move)

    explicit mouse_move(std::double_t t_mouse_x, std::double_t t_mouse_y)
        : mouse_x{t_mouse_x},
          mouse_y{t_mouse_y}
    {}

    std::double_t mouse_x{0.0};
    std::double_t mouse_y{0.0};
};

}// namespace polos::input

DEFINE_EVENT_LOG_FORMAT(::polos::input::mouse_move, "Mouse x: {}, Mouse Y: {}", t_event.mouse_x, t_event.mouse_y);
#endif// POLOS_INPUT_EVENTS_MOUSE_MOVE_HPP
