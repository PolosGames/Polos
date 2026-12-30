///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_RENDER_SUBSYSTEM_HPP
#define POLOS_RENDERING_RENDER_SUBSYSTEM_HPP

#include "polos/utils/error_code.hpp"

#include <concepts>
#include <cstddef>
#include <functional>
#include <span>
#include <type_traits>
#include <utility>

namespace polos::rendering
{

template<typename T>
concept render_subsystem = requires(T& t_subsystem, typename T::creation_details const& t_details) {
    typename T::creation_details;
    { t_subsystem.create(t_details) } -> std::same_as<result<void>>;
    { t_subsystem.destroy() } -> std::same_as<void>;
};

struct subsystem_entry
{
    std::move_only_function<result<void>()> create_func;
    std::move_only_function<void()>         destroy_func;
};

template<render_subsystem T, typename MakeDetails>
    requires std::invocable<MakeDetails&> && std::same_as<std::invoke_result_t<MakeDetails&>, typename T::creation_details>
auto register_subsystem(T& t_subsystem, MakeDetails t_make_details) -> subsystem_entry
{
    return {
        .create_func = [&t_subsystem, make_details = std::move(t_make_details)]() mutable -> result<void> {
            auto const details = std::invoke(make_details);
            return t_subsystem.create(details);
        },
        .destroy_func =
            [&t_subsystem] {
                t_subsystem.destroy();
            },
    };
}

inline auto destroy_subsystems(std::span<subsystem_entry> t_subsystems, std::size_t& t_initialized_count) -> void
{
    while (t_initialized_count > 0U)
    {
        t_subsystems[--t_initialized_count].destroy_func();
    }
}

inline auto create_subsystems(std::span<subsystem_entry> t_subsystems, std::size_t& t_initialized_count) -> result<void>
{
    while (t_initialized_count < t_subsystems.size())
    {
        auto& subsystem = t_subsystems[t_initialized_count];
        if (auto result = subsystem.create_func(); !result)
        {
            subsystem.destroy_func();
            destroy_subsystems(t_subsystems, t_initialized_count);
            return result;
        }
        ++t_initialized_count;
    }
    return {};
}

}// namespace polos::rendering

#endif// POLOS_RENDERING_RENDER_SUBSYSTEM_HPP
