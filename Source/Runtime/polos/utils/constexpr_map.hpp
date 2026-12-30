///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_UTILS_CONSTEXPR_MAP_HPP
#define POLOS_UTILS_CONSTEXPR_MAP_HPP

#include "polos/logging/log_macros.hpp"
#include "polos/utils/error_code.hpp"
#include "polos/utils/pair.hpp"
#include "polos/utils/utils_error_domain.hpp"

#include <array>
#include <cstdlib>

namespace polos::utils
{
template<typename Key, typename Value, std::size_t Size>
class constexpr_map
{
public:
    constexpr explicit constexpr_map(std::array<pair<Key, Value>, Size> const& t_arr)
        : data{t_arr}
    {}

    [[nodiscard]] constexpr auto at(const Key& t_key) const -> result<Value>
    {
        const auto itr = std::ranges::find_if(data, [&t_key](pair<Key, Value> const& t_val) {
            return t_val.first == t_key;
        });

        if (itr == std::end(data))
        {
            return error_type{utils_errc::kValueNotFoundInMap};
        }
        return itr->second;
    }

    [[nodiscard]] constexpr auto operator[](const Key& t_key) const -> result<Value>
    {
        return at(t_key);
    }

    std::array<pair<Key, Value>, Size> data;
};

template<typename Key, typename Value, std::size_t Size>
constexpr_map(std::array<pair<Key, Value>, Size>) -> constexpr_map<Key, Value, Size>;
}// namespace polos::utils

#endif// POLOS_UTILS_CONSTEXPR_MAP_HPP
