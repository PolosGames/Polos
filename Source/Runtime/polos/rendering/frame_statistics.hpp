///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_FRAME_STATISTICS_HPP
#define POLOS_RENDERING_FRAME_STATISTICS_HPP

#include <cstdint>

namespace polos::rendering
{
struct frame_statistics
{
    int32_t draw_calls{0};
};
}// namespace polos::rendering

#endif// POLOS_RENDERING_FRAME_STATISTICS_HPP
