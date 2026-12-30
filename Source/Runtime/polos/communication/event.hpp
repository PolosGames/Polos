///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_COMMUNICATION_EVENT_HPP
#define POLOS_COMMUNICATION_EVENT_HPP

#include "polos/polos_api.hpp"
#include "polos/utils/string_id.hpp"

#include <cstdint>
#include <format>
#include <sstream>
#include <string>
#include <string_view>

namespace polos::communication
{

/// Base struct for declaring new events.
///
/// Every event should inherit this struct and override the Name function.

struct base_event
{
    virtual ~base_event() = default;
public:
    [[nodiscard]] virtual auto hash() const -> utils::string_id = 0;
};

/// Utility function to quickly get a hash for an event based on the return string of Name()
/// @return hash of the event name based on FNV-1a hashing
template<typename Event>
auto event_hash() -> utils::string_id
{
    std::string const event_name = Event::name();
    return utils::str_hash64(std::string_view{event_name});
}

}// namespace polos::communication

/// Define the default constructor, event name, and hash inside an event declaration.
/// @param EventName name of the event
#define DECLARE_POLOS_EVENT(EventName)                           \
                                                                 \
    EventName() = default;                                       \
    [[nodiscard]] static constexpr auto name() -> char const*    \
    {                                                            \
        return #EventName;                                       \
    }                                                            \
    [[nodiscard]] auto hash() const -> utils::string_id override \
    {                                                            \
        static constexpr utils::string_id kHash = []() {         \
            return polos::utils::str_hash64(#EventName);         \
        }();                                                     \
        return kHash;                                            \
    }


/// Define the event formatter after the event declaration. Refer to fields through t_event.
#define DEFINE_EVENT_LOG_FORMAT(EventName, Fmt, ...)                                               \
    template<>                                                                                     \
    struct std::formatter<EventName> : std::formatter<std::string_view>                            \
    {                                                                                              \
        auto format(EventName const& t_event, std::format_context& t_ctx) const                    \
        {                                                                                          \
            return std::formatter<std::string_view>::format(std::format(Fmt, __VA_ARGS__), t_ctx); \
        }                                                                                          \
    }

/// Define stream insertion and formatting for an event.
#define DEFINE_EVENT_LOG_OSTREAM(EventName, ...)                                  \
    inline std::ostream& operator<<(std::ostream& t_os, EventName const& t_event) \
    {                                                                             \
        return t_os << __VA_ARGS__;                                               \
    }                                                                             \
    template<>                                                                    \
    struct std::formatter<EventName> : std::formatter<std::string_view>           \
    {                                                                             \
        auto format(EventName const& t_event, std::format_context& t_ctx) const   \
        {                                                                         \
            std::ostringstream output;                                            \
            operator<<(output, t_event);                                          \
            return std::formatter<std::string_view>::format(output.str(), t_ctx); \
        }                                                                         \
    }

#endif// POLOS_COMMUNICATION_EVENT_HPP
