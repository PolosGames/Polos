///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_ECS_COMPONENT_HPP
#define POLOS_ECS_COMPONENT_HPP

#include <concepts>
#include <cstdint>
#include <format>
#include <string_view>

namespace polos::ecs
{

enum class component_type : std::uint8_t
{
    kInfo,
    kVisibility,
    kCamera,
    kTransform,
    kEditorCameraController,
    kMeshRenderer,
    kLight,

    kMaxComponents,
};

template<typename T>
concept component = requires {
    { T::kType } -> std::convertible_to<component_type>;
};

inline constexpr std::uint8_t kMaxComponents = static_cast<std::uint8_t>(component_type::kMaxComponents);

}// namespace polos::ecs

#define DEFINE_COMPONENT_LOG_FORMAT(ComponentName, Fmt, ...)                                       \
    template<>                                                                                     \
    struct std::formatter<ComponentName> : std::formatter<std::string_view>                        \
    {                                                                                              \
        auto format(ComponentName const& t_component, std::format_context& t_ctx) const            \
        {                                                                                          \
            return std::formatter<std::string_view>::format(std::format(Fmt, __VA_ARGS__), t_ctx); \
        }                                                                                          \
    }

#endif// POLOS_ECS_COMPONENT_HPP
