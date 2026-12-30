///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/logging/logger.hpp"

#include <quill/Backend.h>
#include <quill/Frontend.h>
#include <quill/LogMacros.h>
#include <quill/sinks/ConsoleSink.h>

#include <array>
#include <string>
#include <utility>

namespace polos::logging
{
namespace
{

auto get_logger(log_context t_context) -> quill::Logger*
{
    static auto const s_loggers = [] {
#if defined(NDEBUG)
        constexpr auto kLevel = quill::LogLevel::Info;
#else
        constexpr auto kLevel = quill::LogLevel::Debug;
#endif
        quill::Backend::start();
        auto                                 sink = quill::Frontend::create_or_get_sink<quill::ConsoleSink>(std::string(get_console_sink_name()));
        quill::PatternFormatterOptions const formatter{
            "%(log_level:<3): %(logger:<6) [%(short_source_location)] %(message)",
            "%H:%M:%S.%Qms",
        };
        std::array const contexts{
            quill::Frontend::create_or_get_logger("POLOS", sink, formatter),
            quill::Frontend::create_or_get_logger("POLLY", sink, formatter),
            quill::Frontend::create_or_get_logger("APP", sink, formatter),
        };
        for (auto* logger : contexts)
        {
            logger->set_log_level(kLevel);
        }
        return contexts;
    }();
    return s_loggers[std::to_underlying(t_context)];
}

auto to_quill_level(log_level t_level) -> quill::LogLevel
{
    constexpr std::array kLevels{
        quill::LogLevel::TraceL1,
        quill::LogLevel::Debug,
        quill::LogLevel::Info,
        quill::LogLevel::Warning,
        quill::LogLevel::Error,
        quill::LogLevel::Critical,
    };
    return kLevels[std::to_underlying(t_level)];
}

}// namespace

auto get_console_sink_name() -> std::string_view
{
    return "pl_std_sink";
}

auto should_log(log_context t_context, log_level t_level) -> bool
{
    return get_logger(t_context)->should_log_statement(to_quill_level(t_level));
}

void write_log(log_context t_context, log_level t_level, std::string_view t_message, std::source_location t_location)
{
    auto*      logger = get_logger(t_context);
    auto const level  = to_quill_level(t_level);
    QUILL_LOG_RUNTIME_METADATA(logger, level, t_location.file_name(), t_location.line(), t_location.function_name(), "{}", t_message);
}

void flush_logger(log_context t_context)
{
    get_logger(t_context)->flush_log();
}

void shutdown() noexcept
{
    quill::Backend::stop();
}

}// namespace polos::logging
