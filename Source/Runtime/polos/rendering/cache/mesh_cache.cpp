///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/rendering/cache/mesh_cache.hpp"

#include "polos/logging/log_macros.hpp"
#include "polos/rendering/vk/vulkan_utils.hpp"
#include "polos/utils/assert.hpp"
#include "polos/utils/profiling.hpp"
#include "polos/utils/string_map.hpp"

#include <algorithm>
#include <cstddef>
#include <span>

namespace polos::rendering
{

namespace
{

constexpr VkDeviceSize const kGrowthAmount{64ULL * 1024ULL * 1024ULL};

struct alignas(16) gpu_mesh_bounds
{
    glm::vec4 min;
    glm::vec4 max;
};

auto compute_bounds(std::span<mesh_vertex const> t_vertices) -> aabb
{
    auto const initial = t_vertices.front().position;
    aabb       bounds{.max = initial, .min = initial};
    for (auto const& vertex : t_vertices.subspan(1))
    {
        bounds.max = glm::max(bounds.max, vertex.position);
        bounds.min = glm::min(bounds.min, vertex.position);
    }
    return bounds;
}

}// namespace

mesh_cache* mesh_cache::s_instance = nullptr;

auto mesh_cache::get() -> mesh_cache&
{
    return *s_instance;
}

mesh_cache::mesh_cache()
{
    s_instance = this;
}

mesh_cache::~mesh_cache()
{
    s_instance = nullptr;
}

auto mesh_cache::create(creation_details const&) -> result<void>
{
    m_vertex_buffer = buffer::create(
        buffer_description{
            .size                = static_cast<VkDeviceSize>(128U * 1024U * 1024U),// Initial 128MB
            .usage               = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
            .residence           = memory_residence::kDevice,
            .host_access         = host_access_flags::kNone,
            .persistently_mapped = false,
        });

    PL_ASSERT(nullptr != m_vertex_buffer, "Vertex mega buffer was not created");

    m_index_buffer = buffer::create(
        buffer_description{
            .size                = static_cast<VkDeviceSize>(64U * 1024U * 1024U),// Initial 64MB
            .usage               = VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
            .residence           = memory_residence::kDevice,
            .host_access         = host_access_flags::kNone,
            .persistently_mapped = false,
        });

    PL_ASSERT(nullptr != m_index_buffer, "Index mega buffer was not created");

    m_mesh_bounds_buffer = buffer::create(
        buffer_description{
            .size                = 4096ULL * sizeof(gpu_mesh_bounds),
            .usage               = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
            .residence           = memory_residence::kDevice,
            .host_access         = host_access_flags::kSeqWrite,
            .persistently_mapped = true,
        });

    PL_ASSERT(nullptr != m_mesh_bounds_buffer, "Mesh bounds buffer was not created");

    for (size_t i{0U}; i < settings::kMaxFramesInFlight; ++i)
    {
        m_mesh_info_buffer[i] = buffer::create(
            buffer_description{
                .size                = 4096ULL * sizeof(VkDrawIndexedIndirectCommand),
                .usage               = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT,
                .residence           = memory_residence::kDevice,
                .host_access         = host_access_flags::kSeqWrite,
                .persistently_mapped = true,
            });

        PL_ASSERT(nullptr != m_mesh_info_buffer[i], "Mesh Info buffer was not created");
    }

    return {};
}

auto mesh_cache::destroy() -> void
{
    m_vertex_buffer.reset();
    m_index_buffer.reset();
    m_mesh_bounds_buffer.reset();
    for (auto& info_buffer : m_mesh_info_buffer)
    {
        info_buffer.reset();
    }
    m_mesh_instances.clear();
    m_mesh_infos.clear();
    m_mesh_uses.clear();
    m_meshes.clear();
    m_mesh_aliases.clear();
    m_vertex_head = 0U;
    m_index_head  = 0U;
    m_mesh_count  = 0U;
}

auto mesh_cache::add_mesh(resource_id const t_id, mesh_primitive_data const& t_mesh) -> resource_id
{
    if (m_meshes.contains(t_id))
    {
        return t_id;
    }

    LogDebug("Adding to mesh cache: {}", t_mesh.name);

    auto const vert_data = std::span(t_mesh.primitive_vertices);
    auto const ind_data  = std::span(t_mesh.primitive_indices);
    PL_ASSERT(!vert_data.empty() && !ind_data.empty(), "MeshPrimitive must contain non-empty vertices and indices");

    while (m_vertex_head + vert_data.size_bytes() > m_vertex_buffer->size)
    {
        PL_ASSERT(m_vertex_buffer->resize(m_vertex_buffer->size + kGrowthAmount), "Unable to resize mesh vertices");
    }

    while (m_index_head + ind_data.size_bytes() > m_index_buffer->size)
    {
        PL_ASSERT(m_index_buffer->resize(m_index_buffer->size + kGrowthAmount), "Unable to resize mesh indices");
    }

    PL_ASSERT(m_vertex_buffer->upload(std::as_bytes(vert_data), m_vertex_head), "Unable to upload mesh vertices to mega buffer");
    PL_ASSERT(m_index_buffer->upload(std::as_bytes(ind_data), m_index_head), "Unable to upload mesh indices to mega buffer");

    m_mesh_infos.push_back(
        VkDrawIndexedIndirectCommand{
            .indexCount    = to_vk_size(ind_data.size()),
            .instanceCount = 0U,
            .firstIndex    = to_vk_size(m_index_head / sizeof(uint32_t)),
            .vertexOffset  = static_cast<int32_t>(m_vertex_head / sizeof(mesh_vertex)),
            .firstInstance = 0U,
        });

    m_vertex_head += vert_data.size_bytes();
    m_index_head += ind_data.size_bytes();
    m_mesh_instances.push_back(0U);

    auto const            bounds = t_mesh.bounds ? *t_mesh.bounds : compute_bounds(vert_data);
    gpu_mesh_bounds const gpu_bounds{.min = glm::vec4(bounds.min, 0.0F), .max = glm::vec4(bounds.max, 0.0F)};
    auto const            bounds_offset = m_mesh_count * sizeof(gpu_mesh_bounds);
    while (bounds_offset + sizeof(gpu_mesh_bounds) > m_mesh_bounds_buffer->size)
    {
        PL_ASSERT(m_mesh_bounds_buffer->resize(m_mesh_bounds_buffer->size * 2ULL), "Unable to resize mesh bounds buffer");
    }
    m_mesh_bounds_buffer->write(&gpu_bounds, sizeof(gpu_mesh_bounds), bounds_offset);

    auto const name = t_mesh.name.empty() ? t_id : utils::register_string(t_mesh.name);
    m_meshes.emplace(t_id, mesh_primitive{.name = name, .index = m_mesh_count++, .material = t_mesh.material, .bounds = bounds});
    if (name != t_id)
    {
        // Existing scenes may refer to imported primitives by their unqualified names.
        m_mesh_aliases.try_emplace(name, t_id);
    }

    return t_id;
}

auto mesh_cache::get_mesh(resource_id const t_id) const -> mesh_primitive const*
{
    auto const found = m_meshes.find(t_id);
    if (found != m_meshes.end())
    {
        return &found->second;
    }

    auto const previous_id = m_mesh_aliases.find(t_id);
    return previous_id != m_mesh_aliases.end() ? &m_meshes.at(previous_id->second) : nullptr;
}

auto mesh_cache::has_mesh(resource_id const t_id) const -> bool
{
    return get_mesh(t_id) != nullptr;
}

auto mesh_cache::get_mesh_index(resource_id const t_id) const -> mesh_index
{
    if (auto const* mesh = get_mesh(t_id))
    {
        return mesh->index;
    }

    LogError("Mesh doesn't exist with name {}", utils::get_string_from_id(t_id));
    return kInvalidMeshId;
}

auto mesh_cache::get_vertex_buffer() -> VkBuffer
{
    return m_vertex_buffer->buf;
}

auto mesh_cache::get_index_buffer() -> VkBuffer
{
    return m_index_buffer->buf;
}

auto mesh_cache::get_mesh_bounds_buffer() -> VkBuffer
{
    return m_mesh_bounds_buffer->buf;
}

auto mesh_cache::get_mesh_bounds_buffer_size() const -> VkDeviceSize
{
    return m_mesh_bounds_buffer->size;
}

auto mesh_cache::get_mesh_count() -> uint32_t
{
    return m_mesh_count;
}

auto mesh_cache::get_indirect_command_buffer_by_frame_slot(uint32_t const t_frame_slot) -> VkBuffer
{
    return m_mesh_info_buffer[t_frame_slot]->buf;
}

auto mesh_cache::increase_mesh_use(resource_id const t_id) -> void
{
    increase_mesh_use_by_index(get_mesh_index(t_id));
}

auto mesh_cache::decrease_mesh_use(resource_id const t_id) -> void
{
    decrease_mesh_use_by_index(get_mesh_index(t_id));
}

auto mesh_cache::increase_mesh_use_by_index(mesh_index const t_mesh_index) -> void
{
    if (t_mesh_index >= m_mesh_count)
    {
        return;
    }

    auto itr = std::ranges::find(m_mesh_uses, t_mesh_index, &utils::pair<mesh_index, int32_t>::first);
    if (itr != m_mesh_uses.end())
    {
        ++itr->second;
    }
    else
    {
        m_mesh_uses.push_back({.first = t_mesh_index, .second = 1});
    }
}

auto mesh_cache::decrease_mesh_use_by_index(mesh_index const t_mesh_index) -> void
{
    if (t_mesh_index >= m_mesh_count)
    {
        return;
    }

    auto itr = std::ranges::find(m_mesh_uses, t_mesh_index, &utils::pair<mesh_index, int32_t>::first);
    if (itr != m_mesh_uses.end())
    {
        --itr->second;
    }
    else
    {
        m_mesh_uses.push_back({.first = t_mesh_index, .second = -1});
    }
}

auto mesh_cache::flush_mesh_uses(uint32_t const t_frame_slot) -> void
{
    POLOS_PROFILE_ZONE("Update indirect draw commands");
    if (!m_mesh_uses.empty())
    {
        for (auto const& mesh_use : m_mesh_uses)
        {
            int32_t const total_use          = std::max(static_cast<int32_t>(m_mesh_instances[mesh_use.first]) + mesh_use.second, 0);
            m_mesh_instances[mesh_use.first] = static_cast<uint32_t>(total_use);
        }

        uint32_t running_offset{0U};
        for (size_t i{0U}; i < m_mesh_infos.size(); ++i)
        {
            m_mesh_infos[i].instanceCount = 0U;
            m_mesh_infos[i].firstInstance = running_offset;
            running_offset += m_mesh_instances[i];
        }

        m_mesh_uses.clear();
    }

    if (m_mesh_count > 0U)
    {
        auto const required_bytes = m_mesh_count * sizeof(VkDrawIndexedIndirectCommand);
        PL_ASSERT(required_bytes <= m_mesh_info_buffer[t_frame_slot]->size, "Exceeded indirect command buffer capacity");
        m_mesh_info_buffer[t_frame_slot]->write(m_mesh_infos.data(), required_bytes);
    }
}


}// namespace polos::rendering
