///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_ECS_SYSTEMS_LIGHT_COLLECTION_SYSTEM_HPP
#define POLOS_ECS_SYSTEMS_LIGHT_COLLECTION_SYSTEM_HPP

#include "polos/polos_api.hpp"

namespace polos::scene
{
class scene;
}// namespace polos::scene

namespace polos::ecs
{
class POLOS_API light_collection_system
{
public:
    void update(scene::scene* t_scene);
};
}// namespace polos::ecs

#endif// POLOS_ECS_SYSTEMS_LIGHT_COLLECTION_SYSTEM_HPP
