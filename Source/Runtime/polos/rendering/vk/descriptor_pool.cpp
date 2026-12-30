///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/rendering/vk/descriptor_pool.hpp"

#include "polos/rendering/vk/vulkan_device.hpp"
#include "polos/rendering/vk/vulkan_utils.hpp"
#include "polos/utils/assert.hpp"

#include <algorithm>
#include <utility>

namespace polos::rendering
{

descriptor_pool::descriptor_pool(std::span<VkDescriptorPoolSize const> t_pool_sizes, uint32_t const t_max_sets, VkDescriptorPoolCreateFlags const t_flags)
    : m_device{vulkan_device::get().logi_device}
{
    VkDescriptorPoolCreateInfo const pool_info{
        .sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
        .pNext         = nullptr,
        .flags         = t_flags,
        .maxSets       = t_max_sets,
        .poolSizeCount = to_vk_size(t_pool_sizes.size()),
        .pPoolSizes    = t_pool_sizes.data(),
    };

    PL_ASSERT(VK_SUCCESS == vkCreateDescriptorPool(m_device, &pool_info, nullptr, &m_pool), "Failed to create descriptor pool");
}

descriptor_pool::descriptor_pool(descriptor_pool&& t_other)
    : m_device{std::exchange(t_other.m_device, VK_NULL_HANDLE)},
      m_pool{std::exchange(t_other.m_pool, VK_NULL_HANDLE)},
      m_set_groups{std::move(t_other.m_set_groups)}
{}

descriptor_pool& descriptor_pool::operator=(descriptor_pool&& t_other)
{
    if (this != &t_other)
    {
        reset_();

        m_device     = std::exchange(t_other.m_device, VK_NULL_HANDLE);
        m_pool       = std::exchange(t_other.m_pool, VK_NULL_HANDLE);
        m_set_groups = std::move(t_other.m_set_groups);
    }

    return *this;
}

descriptor_pool::~descriptor_pool()
{
    reset_();
}

void descriptor_pool::reset_()
{
    if (VK_NULL_HANDLE == m_device)
    {
        return;
    }

    vkDestroyDescriptorPool(m_device, std::exchange(m_pool, VK_NULL_HANDLE), nullptr);

    for (auto& group : m_set_groups)
    {
        for (auto const& set : group.sets)
        {
            set->m_handle = VK_NULL_HANDLE;
        }

        vkDestroyDescriptorSetLayout(m_device, group.layout, nullptr);
    }

    m_set_groups.clear();
    m_device = VK_NULL_HANDLE;
}

void descriptor_pool::create_set_(
    std::span<VkDescriptorSetLayoutBinding const> const t_bindings,
    std::uint32_t const                                 t_set_count,
    VkDescriptorSetLayoutCreateFlags const              t_layout_flags,
    void const* const                                   t_layout_next,
    void const* const                                   t_allocation_next)
{
    VkDescriptorSetLayoutCreateInfo const layout_info{
        .sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .pNext        = t_layout_next,
        .flags        = t_layout_flags,
        .bindingCount = to_vk_size(t_bindings.size()),
        .pBindings    = t_bindings.data(),
    };

    auto& group = m_set_groups.emplace_back();
    group.bindings.reserve(t_bindings.size());
    for (auto const& vk_binding : t_bindings)
    {
        group.bindings.push_back(
            binding{
                .index = vk_binding.binding,
                .type  = vk_binding.descriptorType,
            });
    }

    PL_ASSERT(VK_SUCCESS == vkCreateDescriptorSetLayout(m_device, &layout_info, nullptr, &group.layout), "Failed to create descriptor set layout");

    std::vector<VkDescriptorSetLayout> const layouts(t_set_count, group.layout);
    std::vector<VkDescriptorSet>             handles(t_set_count);

    VkDescriptorSetAllocateInfo const allocate_info{
        .sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
        .pNext              = t_allocation_next,
        .descriptorPool     = m_pool,
        .descriptorSetCount = t_set_count,
        .pSetLayouts        = layouts.data(),
    };

    PL_ASSERT(VK_SUCCESS == vkAllocateDescriptorSets(m_device, &allocate_info, handles.data()), "Failed to allocate descriptor sets");

    group.sets.reserve(t_set_count);
    for (auto* handle : handles)
    {
        group.sets.push_back(std::shared_ptr<descriptor_set>{new descriptor_set{handle, group.bindings.size()}});
    }
}

auto descriptor_pool::get_set(std::uint32_t const t_set_index, std::uint32_t const t_frame_slot) const -> std::weak_ptr<descriptor_set>
{
    return m_set_groups[t_set_index].sets[t_frame_slot];
}

auto descriptor_pool::get_set_handle(std::uint32_t const t_set_index, std::uint32_t const t_frame_slot) const -> VkDescriptorSet
{
    return m_set_groups[t_set_index].sets[t_frame_slot]->m_handle;
}

auto descriptor_pool::get_set_layout_at_index(std::uint32_t const t_set_index) const -> VkDescriptorSetLayout
{
    return m_set_groups[t_set_index].layout;
}

void descriptor_pool::update_buffers(
    std::uint32_t const                         t_set_index,
    std::uint32_t const                         t_frame_slot,
    std::initializer_list<buffer_binding> const t_bindings) const
{
    auto const&                       group           = m_set_groups[t_set_index];
    auto const&                       set             = group.sets[t_frame_slot];
    auto const&                       layout_bindings = group.bindings;
    std::vector<VkWriteDescriptorSet> writes;

    for (auto const& input : t_bindings)
    {
        auto const binding = std::ranges::find(layout_bindings, input.binding, &binding::index);

        auto& bound = set->m_buffer_bindings[static_cast<std::size_t>(binding - layout_bindings.begin())];
        if (bound.buffer == input.buffer && bound.offset == input.offset && bound.range == input.range)
        {
            continue;
        }

        if (writes.empty())
        {
            writes.reserve(t_bindings.size());
        }

        bound = {
            .buffer = input.buffer,
            .offset = input.offset,
            .range  = input.range,
        };

        writes.push_back({
            .sType            = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .pNext            = nullptr,
            .dstSet           = set->m_handle,
            .dstBinding       = input.binding,
            .dstArrayElement  = 0U,
            .descriptorCount  = 1U,
            .descriptorType   = binding->type,
            .pImageInfo       = nullptr,
            .pBufferInfo      = &bound,
            .pTexelBufferView = nullptr,
        });
    }

    if (!writes.empty())
    {
        vkUpdateDescriptorSets(m_device, to_vk_size(writes.size()), writes.data(), 0U, nullptr);
    }
}

void descriptor_pool::update_image(
    std::uint32_t const          t_set_index,
    std::uint32_t const          t_binding,
    std::uint32_t const          t_array_element,
    VkDescriptorImageInfo const& t_image,
    std::uint32_t const          t_frame_slot) const
{
    auto* const set = get_set_handle(t_set_index, t_frame_slot);

    auto const&                layout_bindings = m_set_groups[t_set_index].bindings;
    auto const                 binding         = std::ranges::find(layout_bindings, t_binding, &binding::index);
    VkWriteDescriptorSet const write{
        .sType            = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .pNext            = nullptr,
        .dstSet           = set,
        .dstBinding       = t_binding,
        .dstArrayElement  = t_array_element,
        .descriptorCount  = 1U,
        .descriptorType   = binding->type,
        .pImageInfo       = &t_image,
        .pBufferInfo      = nullptr,
        .pTexelBufferView = nullptr,
    };

    vkUpdateDescriptorSets(m_device, 1U, &write, 0U, nullptr);
}

}// namespace polos::rendering
