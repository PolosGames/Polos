///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_INPUT_EVENTS_KEY_RELEASE_HPP
#define POLOS_INPUT_EVENTS_KEY_RELEASE_HPP

#include "polos/communication/event.hpp"

namespace polos::input
{

struct key_release final : communication::base_event// NOLINT
{
    DECLARE_POLOS_EVENT(key_release);

    explicit key_release(std::int32_t t_key)
        : key{t_key}
    {}

    std::int32_t key{0};
};

}// namespace polos::input

DEFINE_EVENT_LOG_FORMAT(::polos::input::key_release, "Released Key: {}", t_event.key);

#endif// POLOS_INPUT_EVENTS_KEY_RELEASE_HPP
