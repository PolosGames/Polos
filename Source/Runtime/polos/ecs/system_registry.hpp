///
/// Copyright (c) 2026 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_ECS_SYSTEM_REGISTRY_HPP
#define POLOS_ECS_SYSTEM_REGISTRY_HPP

#include <functional>
#include <utility>
#include <vector>

namespace polos::scene
{
class scene;
}// namespace polos::scene

namespace polos::ecs
{
class system_registry
{
public:
    using system_update = std::move_only_function<void(scene::scene*, float)>;

    system_registry();
    ~system_registry();

    [[nodiscard]] static auto get() -> system_registry&;

    void register_system(system_update&& t_update);
    void update_all(scene::scene* t_scene, float t_delta_time);
private:
    static system_registry* s_instance;

    std::vector<system_update> m_systems;
};
}// namespace polos::ecs

#endif// POLOS_ECS_SYSTEM_REGISTRY_HPP
