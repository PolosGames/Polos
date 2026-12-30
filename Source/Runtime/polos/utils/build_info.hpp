///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_UTILS_BUILD_INFO_HPP
#define POLOS_UTILS_BUILD_INFO_HPP

#include "polos/polos_api.hpp"

#include <cstdint>
#include <format>
#include <string>

namespace polos::utils
{

struct build_info
{
    std::uint32_t commit_count{0U};// git rev-list --count HEAD, same on every clone
    std::uint32_t build_number{0U};// local to one build directory, +1 per rebuild
    char const*   commit{""};      // short sha, "-dirty" when the tree has changes
    char const*   timestamp{""};   // UTC, "%Y-%m-%d %H:%M"
    char const*   version{""};     // semantic version from the root VERSION file
};

/// Build and version information for the entire engine.
POLOS_API auto get_build_info() -> build_info const&;

inline auto format_build_info(build_info const& t_info) -> std::string
{
    return std::format("{} (build {}.{}) | {} | {}", t_info.version, t_info.commit_count, t_info.build_number, t_info.timestamp, t_info.commit);
}

}// namespace polos::utils

#endif// POLOS_UTILS_BUILD_INFO_HPP
