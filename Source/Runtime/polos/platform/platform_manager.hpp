///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_PLATFORM_PLATFORM_MANAGER_HPP
#define POLOS_PLATFORM_PLATFORM_MANAGER_HPP

#include "polos/platform/i_window_surface.hpp"
#include "polos/polos_api.hpp"

#include <cstdint>
#include <memory>
#include <string_view>

struct GLFWwindow;

namespace polos::core
{
class engine;
}// namespace polos::core

namespace polos::platform
{

class glfw_window_surface;

class POLOS_API platform_manager
{
public:
    platform_manager();
    ~platform_manager();

    platform_manager(platform_manager const&) = delete;
    platform_manager(platform_manager&&)      = delete;

    platform_manager& operator=(platform_manager const&) = delete;
    platform_manager& operator=(platform_manager&&)      = delete;

    static auto get() -> platform_manager&;

    auto               create_new_window(std::int32_t t_width, std::int32_t t_height, std::string_view t_title) -> bool;
    auto               change_window_title(std::string_view t_title) -> void;
    auto               process_window_events(bool t_wait) -> void;
    [[nodiscard]] auto get_main_window() const -> GLFWwindow*;
    [[nodiscard]] auto get_window_surface() const -> i_window_surface&;
private:
    static platform_manager* s_instance;

    GLFWwindow*                          m_window{nullptr};
    std::unique_ptr<glfw_window_surface> m_window_surface;
    bool                                 m_glfw_initialized{false};
};

}// namespace polos::platform

#endif// POLOS_PLATFORM_PLATFORM_MANAGER_HPP
