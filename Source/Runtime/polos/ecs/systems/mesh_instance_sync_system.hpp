///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_ECS_SYSTEMS_MESH_INSTANCE_SYNC_SYSTEM_HPP
#define POLOS_ECS_SYSTEMS_MESH_INSTANCE_SYNC_SYSTEM_HPP

#include "polos/ecs/entity.hpp"
#include "polos/polos_api.hpp"

namespace polos::scene
{
class scene;
}// namespace polos::scene

namespace polos::ecs
{
class POLOS_API mesh_instance_sync_system
{
public:
    void update(scene::scene* t_scene);
private:
    static void update_instance_(scene::scene& t_scene, entity_handle t_entity);
};
}// namespace polos::ecs

#endif// POLOS_ECS_SYSTEMS_MESH_INSTANCE_SYNC_SYSTEM_HPP
