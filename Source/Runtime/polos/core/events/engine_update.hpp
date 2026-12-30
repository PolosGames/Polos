///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_CORE_EVENTS_ENGINE_UPDATE_HPP
#define POLOS_CORE_EVENTS_ENGINE_UPDATE_HPP

#include "polos/communication/event.hpp"

namespace polos::core
{

struct engine_update final : communication::base_event
{
    DECLARE_POLOS_EVENT(engine_update)

    explicit engine_update(float t_delta_time)
        : delta_time{t_delta_time}
    {}

    float delta_time{0.0F};
};

}// namespace polos::core

DEFINE_EVENT_LOG_FORMAT(::polos::core::engine_update, "Delta Time: {:.4f}", t_event.delta_time);

#endif// POLOS_CORE_EVENTS_ENGINE_UPDATE_HPP
