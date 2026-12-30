///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_UTILS_TIME_HPP
#define POLOS_UTILS_TIME_HPP

#include <chrono>
#include <cstdint>

namespace polos
{

using clock      = std::chrono::high_resolution_clock;
using duration   = std::chrono::microseconds;
using time_point = std::chrono::time_point<clock, duration>;

namespace utils
{

inline auto get_time_now() -> time_point
{
    return std::chrono::time_point_cast<duration>(clock::now());
}

constexpr auto convert_to_seconds(std::chrono::microseconds const t_usecs) -> float
{
    return static_cast<float>(t_usecs.count()) * 0.001F * 0.001F;// NOLINT
}

constexpr auto convert_to_microseconds(std::chrono::milliseconds const t_msecs) -> duration
{
    return std::chrono::duration_cast<duration>(t_msecs);
}

constexpr auto convert_to_microseconds(std::chrono::seconds const t_secs) -> duration
{
    return convert_to_microseconds(std::chrono::milliseconds{t_secs.count() * 1000});// NOLINT
}

constexpr auto convert_to_microseconds(std::chrono::minutes const t_mins) -> duration
{
    return std::chrono::duration_cast<duration>(t_mins);
}

}// namespace utils
}// namespace polos

constexpr polos::duration operator""_min(unsigned long long t_time)
{
    return polos::utils::convert_to_microseconds(std::chrono::minutes(t_time));
}
constexpr polos::duration operator""_sec(unsigned long long t_time)
{
    return polos::utils::convert_to_microseconds(std::chrono::seconds(t_time));
}
constexpr polos::duration operator""_ms(unsigned long long t_time)
{
    return polos::utils::convert_to_microseconds(std::chrono::milliseconds(t_time));
}

#endif// POLOS_UTILS_TIME_HPP
