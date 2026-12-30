///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_UTILS_SCOPED_TIMER_HPP
#define POLOS_UTILS_SCOPED_TIMER_HPP

#include "polos/logging/log_macros.hpp"
#include "polos/utils/macro_utilities.hpp"
#include "polos/utils/time.hpp"

namespace polos::utils
{

/// @brief Used for timing scopes.
///
/// @example
/// ```cpp
/// {
///   CREATE_SCOPED_TIMER("Main Loop");
///   std::cout << "Hello from scope";
/// }
///
/// Output:
/// [Starting timer for scope: "Main Loop"]
/// [Scope: "Main Loop", took: 1.0002s]
/// ```
class scoped_timer
{
public:
    explicit scoped_timer(std::string t_name)
        : m_name{t_name},
          m_start{get_time_now()}
    {
        LogInfo("Starting timer for scope: \"{}\"", m_name);
    }
    ~scoped_timer()
    {
        auto const passed_time = get_time_now() - m_start;

        LogInfo("Scope: \"{}\", took: {}s", m_name, (static_cast<float>(passed_time.count()) * 0.001f * 0.001f));
    }

    scoped_timer(scoped_timer const&)            = delete;
    scoped_timer(scoped_timer&&)                 = delete;
    scoped_timer& operator=(scoped_timer&&)      = delete;
    scoped_timer& operator=(scoped_timer const&) = delete;
private:
    std::string m_name;
    time_point  m_start;
};
}// namespace polos::utils

/// Preferred method of creating a ScopedTimer. Needs to be called at the top of the scope preferably.
/// @param NAME quoted string name of the ScopedTimer
#define CREATE_SCOPED_TIMER(NAME) polos::utils::scoped_timer PL_ANON_NAME(scopedtimer)(NAME)

#endif// POLOS_UTILS_SCOPED_TIMER_HPP
