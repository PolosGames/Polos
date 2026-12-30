///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_UTILS_TRIPLET_HPP
#define POLOS_UTILS_TRIPLET_HPP

#include <compare>
#include <utility>

namespace polos::utils
{

template<typename F, typename S, typename T>
struct triplet
{
    F first;
    S second;
    T third;

    auto operator<=>(triplet const&) const = default;
};

template<typename F, typename S, typename T>
triplet(F, S, T) -> triplet<F, S, T>;

template<typename F, typename S, typename T>
constexpr auto make_triplet(F& t_first, S& t_second, T& t_third) -> triplet<F, S, T>
{
    return triplet<F, S, T>{.first = t_first, .second = t_second, .third = t_third};
}

template<typename F, typename S, typename T>
constexpr auto make_triplet(F&& t_first, S&& t_second, T&& t_third) -> triplet<F, S, T>
{
    return triplet<F, S, T>{.first = std::forward<F>(t_first), .second = std::forward<S>(t_second), .third = std::forward<T>(t_third)};
}


}// namespace polos::utils

#endif// POLOS_UTILS_TRIPLET_HPP
