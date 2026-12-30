///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_COMMUNICATION_EVENT_DEFER_OPTIONS_HPP
#define POLOS_COMMUNICATION_EVENT_DEFER_OPTIONS_HPP

#include <cstdint>

namespace polos::communication
{

enum class event_defer_options : std::uint8_t
{
    kImmediate,// Event is dispatched immediately when Dispatch is called.
    kNextFrame,// Event is queued and dispatched at the beginning of the next frame.
};

}// namespace polos::communication

#endif// POLOS_COMMUNICATION_EVENT_DEFER_OPTIONS_HPP
