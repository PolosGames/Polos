///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_INPUT_INPUT_STATE_HPP
#define POLOS_INPUT_INPUT_STATE_HPP

#include "polos/polos_api.hpp"

#include <glm/glm.hpp>

#include <bitset>
#include <cstdint>

namespace polos::input
{

struct input_state
{
    std::bitset<512> keys_down;
    std::bitset<512> keys_pressed;
    std::bitset<512> keys_released;

    glm::vec2 mouse_pos;
    glm::vec2 mouse_delta;
};

extern POLOS_API input_state g_input_state;

/// Register input event handlers during engine startup.
POLOS_API auto initialize() -> void;

[[nodiscard]] auto POLOS_API is_key_down(std::int32_t t_key) -> bool;
[[nodiscard]] auto POLOS_API is_key_pressed(std::int32_t t_key) -> bool;
[[nodiscard]] auto POLOS_API is_key_released(std::int32_t t_key) -> bool;

}// namespace polos::input

#endif// POLOS_INPUT_INPUT_STATE_HPP
