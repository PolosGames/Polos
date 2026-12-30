///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_INPUT_EVENTS_KEY_PRESS_HPP
#define POLOS_INPUT_EVENTS_KEY_PRESS_HPP

#include "polos/communication/event.hpp"

namespace polos::input
{

struct key_press final : communication::base_event
{
    DECLARE_POLOS_EVENT(key_press);

    explicit key_press(std::int32_t const t_key)
        : key{t_key}
    {}

    std::int32_t key{0};
};

}// namespace polos::input

DEFINE_EVENT_LOG_FORMAT(::polos::input::key_press, "Pressed Key: {}", t_event.key);

#endif// POLOS_INPUT_EVENTS_KEY_PRESS_HPP
