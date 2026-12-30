///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_CORE_EVENTS_SYSTEM_CREATED_HPP
#define POLOS_CORE_EVENTS_SYSTEM_CREATED_HPP

#include "polos/communication/event.hpp"

namespace polos::core
{

enum class system_type : std::uint8_t
{
    kWindowing,
    kRendering,
    kSystemTypeMax,
};

constexpr std::string_view system_type_to_string(system_type t_type)
{
    switch (t_type)
    {
        case system_type::kWindowing: return "Windowing";
        case system_type::kRendering: return "Rendering";
        default: return "Unknown";
    }
}

struct system_created final : communication::base_event
{
    DECLARE_POLOS_EVENT(system_created)

    explicit system_created(system_type t_system_type)
        : system_type{t_system_type}
    {}

    system_type system_type;
};

}// namespace polos::core

DEFINE_EVENT_LOG_FORMAT(::polos::core::system_created, "System Created: {}", ::polos::core::system_type_to_string(t_event.system_type));

#endif// POLOS_CORE_EVENTS_SYSTEM_CREATED_HPP
