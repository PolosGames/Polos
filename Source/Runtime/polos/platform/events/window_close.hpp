///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_PLATFORM_EVENTS_WINDOW_CLOSE_HPP
#define POLOS_PLATFORM_EVENTS_WINDOW_CLOSE_HPP

#include "polos/communication/event.hpp"

namespace polos::platform
{

struct window_close final : communication::base_event
{
    DECLARE_POLOS_EVENT(window_close);

    explicit window_close(void* t_handle)
        : window_handle{t_handle}
    {}

    void* window_handle{nullptr};
};

}// namespace polos::platform

#endif// POLOS_PLATFORM_EVENTS_WINDOW_CLOSE_HPP
