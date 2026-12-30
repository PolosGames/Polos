///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_PUSH_CONSTANTS_COMPUTE_CULL_DATA_HPP
#define POLOS_RENDERING_PUSH_CONSTANTS_COMPUTE_CULL_DATA_HPP

#include <cstdint>
namespace polos::rendering
{
struct compute_cull_data
{
    uint32_t slot_count;
};
}// namespace polos::rendering

#endif// POLOS_RENDERING_PUSH_CONSTANTS_COMPUTE_CULL_DATA_HPP
