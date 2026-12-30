///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_APP_POLOS_MAIN_HPP
#define POLOS_APP_POLOS_MAIN_HPP

#include "polos/app/i_live_layer.hpp"
#include "polos/core/engine.hpp"
#include "polos/logging/logger.hpp"

namespace polos::app
{
auto create_application(int t_argc, char** t_argv) -> i_live_layer*;
}// namespace polos::app

#ifdef _MSVC_LANG
#    pragma warning(push)
#    pragma warning(disable : 4008)
#endif

int main(int t_argc, char* t_argv[])
{
    auto const result = polos::core::engine::run(polos::app::create_application(t_argc, t_argv));
    polos::logging::shutdown();
    return result;
}

#ifdef _MSVC_LANG
#    pragma warning(pop)
#endif

#endif// POLOS_APP_POLOS_MAIN_HPP
