///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/platform/platform_manager.hpp"

#include "polos/communication/event_bus.hpp"
#include "polos/core/events/engine_terminate.hpp"
#include "polos/input/events/key_press.hpp"
#include "polos/input/events/key_release.hpp"
#include "polos/input/events/mouse_input.hpp"
#include "polos/input/events/mouse_move.hpp"
#include "polos/logging/log_macros.hpp"
#include "polos/platform/events/window_close.hpp"
#include "polos/platform/events/window_focus.hpp"
#include "polos/platform/events/window_framebuffer_resize.hpp"
#include "polos/platform/glfw_window_surface.hpp"
#include "polos/utils/assert.hpp"

#include <GLFW/glfw3.h>

namespace polos::platform
{

namespace
{

#ifndef NDEBUG

enum class glfw_log_level : std::uint8_t
{
    kWarn,
    kError,
    kCritical
};

struct glfw_error_behavior
{
    glfw_log_level level;
    char const*    message;
};

glfw_error_behavior get_glfw_error_behavior(std::int32_t t_error_code)
{
    switch (t_error_code)
    {
        case GLFW_INVALID_ENUM: return {.level = glfw_log_level::kWarn, .message = "GLFW received an invalid enum to it's function! Desc: {0}"};
        case GLFW_INVALID_VALUE: return {.level = glfw_log_level::kWarn, .message = "GLFW received an invalid value to it's function! Desc: {0}"};
        case GLFW_OUT_OF_MEMORY:
            return {.level = glfw_log_level::kCritical, .message = "A memory allocation failed within GLFW or the operating system! Desc: {0}"};
        case GLFW_API_UNAVAILABLE:
            return {.level = glfw_log_level::kError, .message = "GLFW could not find support for the requested API on the system! Desc: {0}"};
        case GLFW_FORMAT_UNAVAILABLE: return {.level = glfw_log_level::kError, .message = "The requested pixel format is not supported! Desc: {0}"};
        default: return {.level = glfw_log_level::kError, .message = ""};
    }
}


void glfw_error_callback(std::int32_t t_error_code, const char* t_description)
{
    auto const behavior = get_glfw_error_behavior(t_error_code);
    if (behavior.message == nullptr)
    {
        LogError("Unknown GLFW error code");
        return;
    }

    switch (behavior.level)
    {
        case glfw_log_level::kWarn: LogWarn("{} {}", behavior.message, t_description); break;
        case glfw_log_level::kError: LogError("{} {}", behavior.message, t_description); break;
        case glfw_log_level::kCritical: LogCritical("{} {}", behavior.message, t_description); break;
    }
}
#endif

void on_window_close()
{
    communication::dispatch_defer<core::engine_terminate>();
}

}// namespace

platform_manager* platform_manager::s_instance{nullptr};

platform_manager::platform_manager()
{
    using namespace polos::communication;

    s_instance = this;

    subscribe<window_close>([](window_close&) {
        on_window_close();
    });

#if defined(__linux__)
    std::string const session_type(std::getenv("XDG_SESSION_TYPE"));// NOLINT

    if (session_type == "wayland")
    {
        LogInfo("GLFW: Setting GLFW platform to Wayland");
        glfwInitHint(GLFW_PLATFORM_WAYLAND, GLFW_TRUE);
    }
    if (session_type == "x11")
    {
        LogInfo("GLFW: Setting GLFW platform to X11");
        glfwInitHint(GLFW_PLATFORM_X11, GLFW_TRUE);
    }
#endif

    glfwInitHint(GLFW_PLATFORM_WAYLAND, GLFW_TRUE);

    PL_ASSERT(glfwInit() == GLFW_TRUE, "Could not initialize GLFW.");// NOLINT
    m_glfw_initialized = true;

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

#ifndef NDEBUG
    glfwSetErrorCallback(glfw_error_callback);
#endif// !NDEBUG
}

platform_manager::~platform_manager()
{
    m_window_surface.reset();
    if (m_glfw_initialized)
    {
        glfwTerminate();
    }

    s_instance = nullptr;
}

platform_manager& platform_manager::get()
{
    return *s_instance;
}

bool platform_manager::create_new_window(std::int32_t t_width, std::int32_t t_height, std::string_view t_title)
{
    std::string const title(t_title);

#if defined(__linux__)
    std::string const session_type(std::getenv("XDG_SESSION_TYPE"));// NOLINT
    if (session_type == "wayland")
    {
        glfwWindowHintString(GLFW_WAYLAND_APP_ID, "PolosApp");
    }
    if (session_type == "x11")
    {
        glfwWindowHintString(GLFW_X11_CLASS_NAME, "PolosApp");
    }
#endif

    m_window = glfwCreateWindow(t_width, t_height, title.c_str(), nullptr, nullptr);
    if (nullptr == m_window)
    {
        LogCritical("Could not create window!");
        return false;
    }

    m_window_surface = std::make_unique<glfw_window_surface>(m_window);

    glfwFocusWindow(m_window);
    glfwSetCursorPos(m_window, static_cast<std::double_t>(t_width) / 2.0, static_cast<std::double_t>(t_height) / 2.0);

    {
        using namespace polos::communication;

        glfwSetWindowCloseCallback(m_window, [](GLFWwindow* t_handle) {
            dispatch_defer<window_close>(t_handle);
        });

        glfwSetWindowFocusCallback(m_window, [](GLFWwindow* /**/, std::int32_t t_is_focused) {
            dispatch_defer<window_focus>(t_is_focused);
        });

        glfwSetFramebufferSizeCallback(m_window, [](GLFWwindow* /**/, std::int32_t t_new_width, std::int32_t t_new_height) {
            dispatch_defer<window_framebuffer_resize>(t_new_width, t_new_height);
        });

        glfwSetWindowSizeCallback(m_window, [](GLFWwindow* /**/, std::int32_t t_new_width, std::int32_t t_new_height) {
            dispatch_defer<window_framebuffer_resize>(t_new_width, t_new_height);
        });

        glfwSetKeyCallback(
            m_window, [](GLFWwindow* /*t_window*/, std::int32_t t_key, std::int32_t /*t_scancode*/, std::int32_t t_action, std::int32_t /*t_mods*/) {
                switch (t_action)
                {
                    case GLFW_RELEASE: dispatch_defer<input::key_release>(t_key); break;
                    case GLFW_PRESS: dispatch_defer<input::key_press>(t_key);
                    default: break;
                }
            });

        glfwSetCursorPosCallback(m_window, [](GLFWwindow* /*t_window*/, double t_xpos, double t_ypos) {
            dispatch_defer<input::mouse_move>(t_xpos, t_ypos);
        });

        glfwSetMouseButtonCallback(m_window, [](GLFWwindow* /*t_window*/, std::int32_t t_button, std::int32_t t_action, std::int32_t /*t_mods*/) {
            dispatch_defer<input::mouse_input>(t_button, t_action);
        });
    }

    return true;
}

void platform_manager::change_window_title(std::string_view const t_title)
{
    std::string const title(t_title);
    glfwSetWindowTitle(m_window, title.c_str());
}

void platform_manager::process_window_events(bool t_wait)
{
    if (t_wait)
    {
        glfwWaitEventsTimeout(0.016);
    }
    else
    {
        glfwPollEvents();
    }
}

GLFWwindow* platform_manager::get_main_window() const
{
    return m_window;
}

auto platform_manager::get_window_surface() const -> i_window_surface&
{
    return *m_window_surface;
}

}// namespace polos::platform
