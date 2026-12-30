///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/ecs/component_pool.hpp"

#include <utility>

namespace polos::ecs
{

component_pool::~component_pool()
{
    destroy();
}

component_pool::component_pool(component_pool&& t_other)
    : type{t_other.type},
      elem_size(t_other.elem_size),
      m_total_components(t_other.m_total_components),
      m_data{t_other.m_data},
      m_destroy{t_other.m_destroy},
      m_initialized{t_other.m_initialized}
{
    t_other.m_data        = nullptr;
    t_other.m_destroy     = nullptr;
    t_other.m_initialized = false;
}

component_pool& component_pool::operator=(component_pool&& t_other)
{
    if (this == &t_other)
    {
        return *this;
    }

    destroy();
    std::swap(type, t_other.type);
    std::swap(elem_size, t_other.elem_size);
    std::swap(m_total_components, t_other.m_total_components);
    std::swap(m_data, t_other.m_data);
    std::swap(m_destroy, t_other.m_destroy);
    std::swap(m_initialized, t_other.m_initialized);

    t_other.m_data        = nullptr;
    t_other.m_destroy     = nullptr;
    t_other.m_initialized = false;

    return *this;
}

auto component_pool::destroy() -> void
{
    if (m_data != nullptr && m_destroy != nullptr)
    {
        m_destroy(m_data);
        m_data    = nullptr;
        m_destroy = nullptr;
    }
    m_total_components = 0U;
    elem_size          = 0U;
    m_initialized      = false;
}

auto component_pool::is_initialized() const -> bool
{
    return m_initialized;
}

auto component_pool::get_total_components() const -> std::uint32_t
{
    return m_total_components;
}

}// namespace polos::ecs