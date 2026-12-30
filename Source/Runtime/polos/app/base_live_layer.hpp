///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_APP_BASE_LIVE_LAYER_HPP
#define POLOS_APP_BASE_LIVE_LAYER_HPP

#include "polos/app/i_live_layer.hpp"
#include "polos/polos_api.hpp"

namespace polos::app
{

class POLOS_API base_live_layer : public i_live_layer
{
public:
    base_live_layer();
    ~base_live_layer() override;

    auto create() -> void override;
    auto destroy() -> void override;

    [[nodiscard]] auto name() const -> char const* override;
};

}// namespace polos::app

#endif// POLOS_APP_BASE_LIVE_LAYER_HPP
