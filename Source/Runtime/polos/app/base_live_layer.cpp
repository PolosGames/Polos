//
// Copyright (c) 2025 Kayra Urfali
// Permission is hereby granted under the MIT License - see LICENSE for details.
//

#include "polos/app/base_live_layer.hpp"

namespace polos::app
{

base_live_layer::base_live_layer()  = default;
base_live_layer::~base_live_layer() = default;

void base_live_layer::create()
{}

void base_live_layer::destroy()
{}

char const* base_live_layer::name() const
{
    return "BaseLiveLayer";
}

}// namespace polos::app