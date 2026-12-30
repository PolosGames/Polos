///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_EVENTS_RENDER_UPDATE_HPP
#define POLOS_RENDERING_EVENTS_RENDER_UPDATE_HPP

#include "polos/communication/event.hpp"

#include <cmath>

namespace polos::rendering
{

struct render_update final : communication::base_event
{
    DECLARE_POLOS_EVENT(render_update)

    explicit render_update(std::float_t t_delta_time)
        : delta_time{t_delta_time}
    {}

    std::float_t delta_time{0.0F};
};

}// namespace polos::rendering

DEFINE_EVENT_LOG_FORMAT(::polos::rendering::render_update, "Delta Time: {:.4f}", t_event.delta_time);

#endif// POLOS_RENDERING_EVENTS_RENDER_UPDATE_HPP
