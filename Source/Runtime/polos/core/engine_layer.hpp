///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_CORE_ENGINE_LAYER_HPP
#define POLOS_CORE_ENGINE_LAYER_HPP

#include "polos/app/base_live_layer.hpp"

namespace polos::core
{

/// @brief Layer that should handle all engine related events and relays needed outputs.
class engine_layer : public app::base_live_layer
{
public:
    engine_layer();
    ~engine_layer() override;
};

}// namespace polos::core

#endif// POLOS_CORE_ENGINE_LAYER_HPP
