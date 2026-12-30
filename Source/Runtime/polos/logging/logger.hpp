///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_LOGGING_LOGGER_HPP
#define POLOS_LOGGING_LOGGER_HPP

#include "polos/polos_api.hpp"

#include <cstdint>
#include <source_location>
#include <string_view>

namespace polos::logging
{

enum class log_context : std::uint8_t
{
    kPolos,
    kPolly,
    kApp,
};

enum class log_level : std::uint8_t
{
    kTrace,
    kDebug,
    kInfo,
    kWarning,
    kError,
    kCritical,
};

[[nodiscard]] POLOS_API auto get_console_sink_name() -> std::string_view;
[[nodiscard]] POLOS_API auto should_log(log_context t_context, log_level t_level) -> bool;
POLOS_API void
write_log(log_context t_context, log_level t_level, std::string_view t_message, std::source_location t_location = std::source_location::current());
POLOS_API void flush_logger(log_context t_context);
POLOS_API void shutdown() noexcept;

}// namespace polos::logging

#endif// POLOS_LOGGING_LOGGER_HPP
