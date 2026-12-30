///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_CACHE_MESH_CACHE_HPP
#define POLOS_RENDERING_CACHE_MESH_CACHE_HPP

#include "polos/polos_api.hpp"
#include "polos/rendering/common.hpp"
#include "polos/rendering/resources/buffer.hpp"
#include "polos/rendering/resources/mesh.hpp"
#include "polos/rendering/settings.hpp"
#include "polos/utils/error_code.hpp"
#include "polos/utils/pair.hpp"

#include <cstdint>
#include <map>
#include <memory>

namespace polos::rendering
{

class POLOS_API mesh_cache
{
public:
    [[nodiscard]] static auto get() -> mesh_cache&;

    struct creation_details
    {
    };

    mesh_cache();
    ~mesh_cache();

    auto create(creation_details const& t_details) -> result<void>;
    auto destroy() -> void;

    [[nodiscard]] auto add_mesh(resource_id t_id, mesh_primitive_data const& t_mesh) -> resource_id;

    [[nodiscard]] auto get_mesh(resource_id t_id) const -> mesh_primitive const*;
    [[nodiscard]] auto has_mesh(resource_id t_id) const -> bool;

    [[nodiscard]] auto get_mesh_index(resource_id t_id) const -> mesh_index;

    [[nodiscard]] auto get_vertex_buffer() -> VkBuffer;
    [[nodiscard]] auto get_index_buffer() -> VkBuffer;
    [[nodiscard]] auto get_mesh_bounds_buffer() -> VkBuffer;
    [[nodiscard]] auto get_mesh_bounds_buffer_size() const -> VkDeviceSize;
    [[nodiscard]] auto get_mesh_count() -> uint32_t;
    [[nodiscard]] auto get_indirect_command_buffer_by_frame_slot(uint32_t t_frame_slot) -> VkBuffer;

    auto increase_mesh_use(resource_id t_id) -> void;
    auto decrease_mesh_use(resource_id t_id) -> void;
    auto increase_mesh_use_by_index(mesh_index t_mesh_index) -> void;
    auto decrease_mesh_use_by_index(mesh_index t_mesh_index) -> void;
    auto flush_mesh_uses(uint32_t t_frame_slot) -> void;
private:
    static mesh_cache* s_instance;

    std::unique_ptr<buffer> m_vertex_buffer;
    std::unique_ptr<buffer> m_index_buffer;

    std::vector<uint32_t>                                             m_mesh_instances;
    std::vector<VkDrawIndexedIndirectCommand>                         m_mesh_infos;
    std::unique_ptr<buffer>                                           m_mesh_bounds_buffer;
    std::array<std::unique_ptr<buffer>, settings::kMaxFramesInFlight> m_mesh_info_buffer;

    // How many new uses added/removed of a specific mesh at a index
    std::vector<utils::pair<mesh_index, int32_t>> m_mesh_uses;

    VkDeviceSize m_vertex_head{0U};
    VkDeviceSize m_index_head{0U};

    std::map<resource_id, mesh_primitive> m_meshes;
    std::map<resource_id, resource_id>    m_mesh_aliases;
    uint32_t                              m_mesh_count{0U};
};
}// namespace polos::rendering

#endif// POLOS_RENDERING_CACHE_MESH_CACHE_HPP
