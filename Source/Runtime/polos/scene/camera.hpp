///
/// Copyright (c) 2026 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_SCENE_CAMERA_HPP
#define POLOS_SCENE_CAMERA_HPP

#include "polos/ecs/settings.hpp"
#include "polos/utils/string_id.hpp"

#include <glm/glm.hpp>

#include <cstdint>
#include <limits>
#include <string_view>

namespace polos::scene
{

enum class camera_type : std::uint8_t
{
    kOrtho,
    kPerspective,
};

constexpr auto camera_type_to_string(camera_type const t_type) -> std::string_view
{
    switch (t_type)
    {
        case camera_type::kOrtho: return "Orthographic";
        case camera_type::kPerspective: return "Perspective";
        default: return "Unknown";
    }
}

using camera_index   = std::uint32_t;
using camera_version = std::uint32_t;

struct camera_handle
{
    camera_index   index;
    camera_version version;

    constexpr auto operator==(camera_handle const&) const -> bool = default;
};

inline constexpr camera_index   kInvalidCameraIndex{static_cast<camera_index>(ecs::settings::kMaxCameras)};
inline constexpr camera_version kInvalidCameraVersion{std::numeric_limits<camera_version>::max()};
inline constexpr camera_handle  kInvalidCameraHandle{
    .index   = kInvalidCameraIndex,
    .version = kInvalidCameraVersion,
};

constexpr auto is_camera_valid(camera_handle const t_handle) -> bool
{
    return t_handle.index < kInvalidCameraIndex && t_handle.version < kInvalidCameraVersion;
}

struct editor_camera_controller
{
    float move_speed{5.0F};
    float look_sensitivity{0.1F};
    bool  enabled{false};
};

struct camera
{
    utils::string_id name{"Camera"_sid};

    glm::vec3 position{0.0F};
    glm::vec3 rotation{0.0F};

    camera_type type{camera_type::kPerspective};
    float       near_z{0.1F};
    float       far_z{1000.0F};
    float       fov{60.0F}; // perspective
    float       size{10.0F};// ortho

    editor_camera_controller controller{};
};

}// namespace polos::scene

#endif// POLOS_SCENE_CAMERA_HPP
