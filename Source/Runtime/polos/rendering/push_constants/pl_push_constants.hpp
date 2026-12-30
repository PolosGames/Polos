///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_PUSH_CONSTANTS_PL_PUSH_CONSTANTS_HPP
#define POLOS_RENDERING_PUSH_CONSTANTS_PL_PUSH_CONSTANTS_HPP

#include "polos/rendering/push_constants/compute_cull_data.hpp"

namespace polos::rendering
{
template<typename T>
struct pl_push_constants
{
    T data;
};

using compute_cull_pc = pl_push_constants<compute_cull_data>;

}// namespace polos::rendering

#endif// POLOS_RENDERING_PUSH_CONSTANTS_PL_PUSH_CONSTANTS_HPP
