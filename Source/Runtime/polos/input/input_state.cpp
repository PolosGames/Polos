///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/input/input_state.hpp"

#include "polos/communication/event_bus.hpp"
#include "polos/core/events/end_frame.hpp"
#include "polos/input/events/key_press.hpp"
#include "polos/input/events/key_release.hpp"
#include "polos/input/events/mouse_input.hpp"
#include "polos/input/events/mouse_move.hpp"
#include "polos/input/events/process_input.hpp"

#include <GLFW/glfw3.h>

#include <cstddef>

namespace polos::input
{

input_state g_input_state{};

namespace
{
auto is_valid_key(std::int32_t t_key) -> bool
{
    return t_key >= 0 && static_cast<std::size_t>(t_key) < g_input_state.keys_down.size();
}

void set_key_down(std::int32_t t_key, bool t_down)
{
    if (!is_valid_key(t_key))
    {
        return;
    }

    auto const index = static_cast<std::size_t>(t_key);
    if (g_input_state.keys_down[index] == t_down)
    {
        return;
    }

    g_input_state.keys_down[index] = t_down;
    if (t_down)
    {
        g_input_state.keys_pressed.set(index);
    }
    else
    {
        g_input_state.keys_released.set(index);
    }
}
}// namespace

auto initialize() -> void
{
    using namespace polos::communication;

    subscribe<key_press>([](key_press& t_event) {
        set_key_down(t_event.key, true);
    });

    subscribe<key_release>([](key_release& t_event) {
        set_key_down(t_event.key, false);
    });

    subscribe<mouse_move>([](mouse_move& t_event) {
        glm::vec2 new_pos         = {t_event.mouse_x, t_event.mouse_y};
        g_input_state.mouse_delta = new_pos - g_input_state.mouse_pos;
        g_input_state.mouse_pos   = new_pos;
    });

    subscribe<mouse_input>([](mouse_input& t_event) {
        set_key_down(t_event.button, t_event.action == GLFW_PRESS);
    });

    subscribe<process_input>([](process_input&) {
        g_input_state.keys_pressed.reset();
        g_input_state.keys_released.reset();
    });

    subscribe<core::end_frame>([](core::end_frame&) {
        g_input_state.mouse_delta = glm::vec2(0.0F);
    });
}

auto is_key_down(std::int32_t t_key) -> bool
{
    return is_valid_key(t_key) && g_input_state.keys_down[static_cast<std::size_t>(t_key)];
}

auto is_key_pressed(std::int32_t t_key) -> bool
{
    return is_valid_key(t_key) && g_input_state.keys_pressed[static_cast<std::size_t>(t_key)];
}

auto is_key_released(std::int32_t t_key) -> bool
{
    return is_valid_key(t_key) && g_input_state.keys_released[static_cast<std::size_t>(t_key)];
}

}// namespace polos::input
