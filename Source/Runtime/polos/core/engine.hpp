///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_CORE_ENGINE_HPP
#define POLOS_CORE_ENGINE_HPP

#include "polos/app/i_live_layer.hpp"
#include "polos/polos_api.hpp"

#include <cstdint>

namespace polos::core
{
class POLOS_API engine
{
public:
    static std::int32_t run(app::i_live_layer* t_app_layer);
};
}// namespace polos::core

#endif// POLOS_CORE_ENGINE_HPP
