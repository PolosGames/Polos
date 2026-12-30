///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_CACHE_MATERIAL_CACHE_HPP
#define POLOS_RENDERING_CACHE_MATERIAL_CACHE_HPP

#include "polos/polos_api.hpp"
#include "polos/rendering/common.hpp"
#include "polos/rendering/resources/material.hpp"

#include <unordered_map>

namespace polos::rendering
{

class POLOS_API material_cache
{
public:
    [[nodiscard]] static auto get() -> material_cache&;

    struct creation_details
    {
    };

    material_cache();
    ~material_cache();

    auto create(creation_details const&) -> result<void>;
    auto destroy() -> void;

    material_cache(material_cache const&)            = delete;
    material_cache(material_cache&&)                 = delete;
    material_cache& operator=(material_cache const&) = delete;
    material_cache& operator=(material_cache&&)      = delete;

    [[nodiscard]] auto add_material(resource_id t_id, material const& t_mat) -> resource_id;
    [[nodiscard]] auto get_material(resource_id t_id) const -> material const*;
private:
    static material_cache* s_instance;

    std::unordered_map<resource_id, material> m_materials;
};

}// namespace polos::rendering

#endif// POLOS_RENDERING_CACHE_MATERIAL_CACHE_HPP
