///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/communication/event_bus.hpp"

#include <vector>

namespace polos::communication
{

event_bus::event_bus() = default;

auto event_bus::get() -> event_bus&
{
    static event_bus s_instance;
    return s_instance;
}

event_bus::~event_bus() = default;

auto event_bus::dispatch_deferred_events() -> void
{
    for (auto& event_ptr : m_deferred_events)
    {
        std::int64_t const event_hash = event_ptr->hash();
        auto const         iter       = m_callbacks.find(event_hash);
        if (iter != m_callbacks.end())
        {
            auto& subscribers_callbacks = iter->second;
            for (auto& callback : subscribers_callbacks)
            {
                callback(*event_ptr);
            }
        }
    }
    m_deferred_events.clear();
}

auto dispatch_deferred_events() -> void
{
    event_bus::get().dispatch_deferred_events();
}

}// namespace polos::communication
