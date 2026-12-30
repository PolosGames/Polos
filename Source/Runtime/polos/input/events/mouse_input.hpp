///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_INPUT_EVENTS_MOUSE_INPUT_HPP
#define POLOS_INPUT_EVENTS_MOUSE_INPUT_HPP

#include "polos/communication/event.hpp"

#include <cstdint>

namespace polos::input
{

struct mouse_input final : communication::base_event
{
    DECLARE_POLOS_EVENT(mouse_input)

    explicit mouse_input(std::int32_t t_button, std::int32_t t_action)
        : button{t_button},
          action{t_action}
    {}

    std::int32_t button{0};
    std::int32_t action{0};
};

}// namespace polos::input

DEFINE_EVENT_LOG_FORMAT(::polos::input::mouse_input, "Mouse x: {}, Mouse Y: {}", t_event.button, t_event.action);

#endif// POLOS_INPUT_EVENTS_MOUSE_INPUT_HPP
