//
// Copyright (c) 2025 Kayra Urfali
// Permission is hereby granted under the MIT License - see LICENSE for details.
//

#include "polos/core/engine_layer.hpp"

#include "polos/communication/event_bus.hpp"
#include "polos/core/events/engine_terminate.hpp"
#include "polos/input/input_state.hpp"

#include <csignal>

namespace polos::core
{

namespace
{

void signal_handler(int t_signal)
{
    std::ignore = t_signal;
    communication::dispatch_now<engine_terminate>();
}

}// namespace

engine_layer::engine_layer()
{
    input::initialize();

    // Set up signal handlers for graceful shutdown
    std::ignore = std::signal(SIGINT, signal_handler);
    std::ignore = std::signal(SIGTERM, signal_handler);
    std::ignore = std::signal(SIGABRT, signal_handler);
}

engine_layer::~engine_layer() = default;

}// namespace polos::core
