///
/// Copyright (c) 2026 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/utils/assert.hpp"

#include <cstdio>
#include <cstdlib>
#include <print>

namespace polos::utils
{

[[noreturn]] auto abort_assertion(char const* t_condition, std::string_view t_reason, std::source_location t_location) -> void
{
    // Keep fatal diagnostics available before logging initializes or after it shuts down.
    std::println(stderr, "PL_ASSERT failed: {}", t_condition);
    std::println(stderr, "Reason: {}", t_reason);
    std::println(stderr, "At {}:{} ({})", t_location.file_name(), t_location.line(), t_location.function_name());
    std::ignore = std::fflush(stderr);
    std::abort();
}

}// namespace polos::utils
