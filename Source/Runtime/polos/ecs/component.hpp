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

enum class ComponentType : std::uint8_t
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
concept Component = requires {
    { T::kType } -> std::convertible_to<ComponentType>;
};

inline constexpr std::uint8_t kMaxComponents = static_cast<std::uint8_t>(ComponentType::kMaxComponents);

}// namespace polos::ecs

#define DEFINE_COMPONENT_LOG_FORMAT(ComponentName, Fmt, ...)                                      \
    template<>                                                                                    \
    struct std::formatter<ComponentName> : std::formatter<std::string_view>                       \
    {                                                                                             \
        auto format(ComponentName const& tComponent, std::format_context& tCtx) const             \
        {                                                                                         \
            return std::formatter<std::string_view>::format(std::format(Fmt, __VA_ARGS__), tCtx); \
        }                                                                                         \
    }

#endif// POLOS_ECS_COMPONENT_HPP
