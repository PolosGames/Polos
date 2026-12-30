///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/rendering/vk/descriptor_pool_builder.hpp"

#include <algorithm>

namespace polos::rendering
{

void descriptor_pool_builder::set_flags(VkDescriptorPoolCreateFlags const t_flags)
{
    m_flags = t_flags;
}

void descriptor_pool_builder::add_pool_size(VkDescriptorType const t_type, std::uint32_t const t_count)
{
    auto const size = std::ranges::find(m_pool_sizes, t_type, &VkDescriptorPoolSize::type);
    if (size != m_pool_sizes.end())
    {
        size->descriptorCount += t_count;
        return;
    }

    m_pool_sizes.push_back({.type = t_type, .descriptorCount = t_count});
}

auto descriptor_pool_builder::set_definition::add_binding(VkDescriptorSetLayoutBinding const t_binding) -> set_definition&
{
    m_bindings.push_back(t_binding);
    return *this;
}

auto descriptor_pool_builder::set_definition::set_layout_flags(VkDescriptorSetLayoutCreateFlags const t_flags) -> set_definition&
{
    m_layout_flags = t_flags;
    return *this;
}

auto descriptor_pool_builder::set_definition::set_layout_next(void const* const t_next) -> set_definition&
{
    m_layout_next = t_next;
    return *this;
}

auto descriptor_pool_builder::set_definition::set_allocation_next(void const* const t_next) -> set_definition&
{
    m_allocation_next = t_next;
    return *this;
}

auto descriptor_pool_builder::add_set(std::uint32_t const t_count) -> set_definition&
{
    auto& set   = m_sets.emplace_back();
    set.m_count = t_count;
    return set;
}

auto descriptor_pool_builder::finalize() const -> descriptor_pool
{
    std::uint32_t max_sets{0U};
    for (auto const& set : m_sets)
    {
        max_sets += set.m_count;
    }

    descriptor_pool pool{m_pool_sizes, max_sets, m_flags};
    for (auto const& set : m_sets)
    {
        pool.create_set_(set.m_bindings, set.m_count, set.m_layout_flags, set.m_layout_next, set.m_allocation_next);
    }

    return pool;
}

}// namespace polos::rendering
