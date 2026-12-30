///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/rendering/cache/material_cache.hpp"

#include "polos/logging/log_macros.hpp"

namespace polos::rendering
{

material_cache* material_cache::s_instance = nullptr;

auto material_cache::get() -> material_cache&
{
    return *s_instance;
}

material_cache::material_cache()
{
    s_instance = this;
}

material_cache::~material_cache()
{
    s_instance = nullptr;
}

auto material_cache::create(creation_details const& /*t_details*/) -> result<void>
{
    m_materials.try_emplace(kDefaultMaterial, material{});

    return {};
}

auto material_cache::destroy() -> void
{
    m_materials.clear();
}

auto material_cache::add_material(resource_id t_id, material const& t_mat) -> resource_id
{
    auto const [itr, success] = m_materials.try_emplace(t_id, t_mat);

    if (!success)
    {
        LogWarn("Trying insert an already existent material.");
    }

    return itr->first;
}

auto material_cache::get_material(resource_id const t_id) const -> material const*
{
    auto const found = m_materials.find(t_id);
    return found != m_materials.end() ? &found->second : nullptr;
}

}// namespace polos::rendering
