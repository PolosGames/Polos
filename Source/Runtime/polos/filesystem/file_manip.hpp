///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_FILESYSTEM_FILE_MANIP_HPP
#define POLOS_FILESYSTEM_FILE_MANIP_HPP

#include "polos/filesystem/file.hpp"
#include "polos/polos_api.hpp"
#include "polos/utils/error_code.hpp"

#include <filesystem>

namespace polos::fs
{

POLOS_API auto read_file(std::filesystem::path const& t_file_path) -> result<file>;
POLOS_API auto read_file(std::string_view t_custom_name, std::filesystem::path const& t_file_path) -> result<file>;

auto read_file(std::string t_file_pathe) -> result<file>     = delete;
auto read_file(char const* t_file_pathe) -> result<file>     = delete;
auto read_file(std::string_view t_file_path) -> result<file> = delete;

}// namespace polos::fs

inline auto operator""_path(char const* t_path_str, std::size_t /*t_size*/) -> std::filesystem::path
{
    return {t_path_str};
}

#endif// POLOS_FILESYSTEM_FILE_MANIP_HPP
