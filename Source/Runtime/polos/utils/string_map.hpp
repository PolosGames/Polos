///
/// Copyright (c) 2026 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_UTILS_STRING_MAP_HPP
#define POLOS_UTILS_STRING_MAP_HPP

#include "polos/polos_api.hpp"
#include "polos/utils/string_id.hpp"

#include <string_view>

namespace polos::utils
{

[[nodiscard]] POLOS_API auto register_string(std::string_view t_string) -> string_id;
[[nodiscard]] POLOS_API auto get_string_from_id(string_id t_id) -> std::string_view;

}// namespace polos::utils

#endif// POLOS_UTILS_STRING_MAP_HPP
