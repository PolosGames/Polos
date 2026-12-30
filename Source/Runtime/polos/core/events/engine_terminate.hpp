///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_CORE_EVENTS_ENGINE_TERMINATE_HPP
#define POLOS_CORE_EVENTS_ENGINE_TERMINATE_HPP

#include "polos/communication/event.hpp"

namespace polos::core
{

struct engine_terminate final : communication::base_event
{
    DECLARE_POLOS_EVENT(engine_terminate)
};

}// namespace polos::core

#endif// POLOS_CORE_EVENTS_ENGINE_TERMINATE_HPP
