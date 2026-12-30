///
/// Copyright (c) 2026 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_ECS_CAMERA_VIEW_PROJECTION_SYSTEM_HPP
#define POLOS_ECS_CAMERA_VIEW_PROJECTION_SYSTEM_HPP

#include "polos/polos_api.hpp"

namespace polos::scene
{
class scene;
}// namespace polos::scene

namespace polos::ecs
{
class POLOS_API camera_view_projection_system
{
public:
    auto update(scene::scene* t_scene) -> void;
};
}// namespace polos::ecs

#endif// POLOS_ECS_CAMERA_VIEW_PROJECTION_SYSTEM_HPP
