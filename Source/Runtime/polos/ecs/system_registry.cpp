///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/ecs/system_registry.hpp"

namespace polos::ecs
{

system_registry* system_registry::s_instance = nullptr;

system_registry::system_registry()
{
    s_instance = this;
}

system_registry::~system_registry()
{
    s_instance = nullptr;
}

auto system_registry::get() -> system_registry&
{
    return *s_instance;
}

void system_registry::register_system(system_update&& t_update)
{
    m_systems.push_back(std::move(t_update));
}

void system_registry::update_all(scene::scene* t_scene, float t_delta_time)
{
    for (auto& update : m_systems)
    {
        std::invoke(update, t_scene, t_delta_time);
    }
}


}// namespace polos::ecs
