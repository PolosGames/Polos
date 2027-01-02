///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_PUSH_CONSTANTS_SCENE_INFO_HPP
#define POLOS_RENDERING_PUSH_CONSTANTS_SCENE_INFO_HPP

#include <cstdint>

namespace polos::rendering
{
struct scene_info
{
    std::uint32_t sky_light_index{0U};
};
}// namespace polos::rendering

#endif// POLOS_RENDERING_PUSH_CONSTANTS_SCENE_INFO_HPP
