///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_UTILS_PAIR_HPP
#define POLOS_UTILS_PAIR_HPP

#include <compare>
#include <utility>

namespace polos::utils
{

template<typename F, typename S>
struct pair
{
    F first;
    S second;

    auto operator<=>(pair const&) const = default;
};

template<typename F, typename S>
pair(F, S) -> pair<F, S>;

template<typename F, typename S>
constexpr auto make_pair(F& t_first, S& t_second) -> pair<F, S>
{
    return pair<F, S>{.first = t_first, .second = t_second};
}

template<typename F, typename S>
constexpr auto make_pair(F&& t_first, S&& t_second) -> pair<F, S>
{
    return pair<F, S>{.first = std::forward<F>(t_first), .second = std::forward<S>(t_second)};
}


}// namespace polos::utils

#endif// POLOS_UTILS_PAIR_HPP
