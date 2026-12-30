///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_ECS_COMPONENT_POOL_HPP
#define POLOS_ECS_COMPONENT_POOL_HPP

#include "polos/ecs/component.hpp"
#include "polos/ecs/settings.hpp"
#include "polos/logging/log_macros.hpp"
#include "polos/polos_api.hpp"

#include <cstdlib>

namespace polos::scene
{
class scene;
class scene_manager;
}// namespace polos::scene

namespace polos::ecs
{

/// @brief Represents a single component's pool. Determined by the ComponentType
/// Initialized with Create<T>() and destroyed with Destroy<T>().
class POLOS_API component_pool
{
public:
    component_pool() = default;
    ~component_pool();
    component_pool(component_pool&& t_other);
    component_pool& operator=(component_pool&& t_other);

    component_pool(component_pool const&)            = delete;
    component_pool& operator=(component_pool const&) = delete;

    template<typename T>
    auto create() -> void
    {
        if (m_data != nullptr)
        {
            LogError("Component Pool already created for component type {}", static_cast<std::uint32_t>(T::kType));
            return;
        }

        m_data    = new T[settings::kMaxEntities]();
        m_destroy = [](void* t_ptr) {
            delete[] static_cast<T*>(t_ptr);
        };
        elem_size = sizeof(T);

        m_initialized = true;
    }

    auto destroy() -> void;

    template<typename T>
    T* get(std::size_t t_index)
    {
        return &static_cast<T*>(m_data)[t_index];
    }

    [[nodiscard]] auto is_initialized() const -> bool;
    [[nodiscard]] auto get_total_components() const -> std::uint32_t;

    component_type type{component_type::kVisibility};
    std::size_t    elem_size{0U};
private:
    friend class scene::scene;
    friend class scene::scene_manager;

    std::uint32_t m_total_components{0U};

    void* m_data{nullptr};
    void (*m_destroy)(void*) = nullptr;
    bool m_initialized{false};
};

}// namespace polos::ecs

#endif// POLOS_ECS_COMPONENT_POOL_HPP
