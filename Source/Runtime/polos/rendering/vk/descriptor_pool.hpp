///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_VK_DESCRIPTOR_POOL_HPP
#define POLOS_RENDERING_VK_DESCRIPTOR_POOL_HPP

#include "polos/rendering/vk/descriptor_set.hpp"

#include <vulkan/vulkan.h>

#include <cstdint>
#include <initializer_list>
#include <memory>
#include <span>
#include <vector>

namespace polos::rendering
{
class descriptor_pool
{
public:
    descriptor_pool()                       = default;
    descriptor_pool(descriptor_pool const&) = delete;
    descriptor_pool(descriptor_pool&& t_other);

    descriptor_pool& operator=(descriptor_pool const&) = delete;
    descriptor_pool& operator=(descriptor_pool&& t_other);
    ~descriptor_pool();

    [[nodiscard]] auto get_set(std::uint32_t t_set_index, std::uint32_t t_frame_slot = 0U) const -> std::weak_ptr<descriptor_set>;
    [[nodiscard]] auto get_set_handle(std::uint32_t t_set_index, std::uint32_t t_frame_slot = 0U) const -> VkDescriptorSet;
    [[nodiscard]] auto get_set_layout_at_index(std::uint32_t t_set_index) const -> VkDescriptorSetLayout;

    struct buffer_binding
    {
        std::uint32_t binding;
        VkBuffer      buffer;
        VkDeviceSize  offset{0U};
        VkDeviceSize  range{VK_WHOLE_SIZE};
    };

    void update_buffers(std::uint32_t t_set_index, std::uint32_t t_frame_slot, std::initializer_list<buffer_binding> t_bindings) const;
    void update_image(
        std::uint32_t                t_set_index,
        std::uint32_t                t_binding,
        std::uint32_t                t_array_element,
        VkDescriptorImageInfo const& t_image,
        std::uint32_t                t_frame_slot = 0U) const;
private:
    friend class descriptor_pool_builder;

    explicit descriptor_pool(std::span<VkDescriptorPoolSize const> t_pool_sizes, uint32_t t_max_sets, VkDescriptorPoolCreateFlags t_flags = 0U);

    void create_set_(
        std::span<VkDescriptorSetLayoutBinding const> t_bindings,
        std::uint32_t                                 t_set_count,
        VkDescriptorSetLayoutCreateFlags              t_layout_flags,
        void const*                                   t_layout_next,
        void const*                                   t_allocation_next);

    struct binding
    {
        std::uint32_t    index;
        VkDescriptorType type;
    };

    struct set_group
    {
        VkDescriptorSetLayout                        layout{VK_NULL_HANDLE};
        std::vector<std::shared_ptr<descriptor_set>> sets;
        std::vector<binding>                         bindings;
    };

    void reset_();

    VkDevice               m_device{VK_NULL_HANDLE};
    VkDescriptorPool       m_pool{VK_NULL_HANDLE};
    std::vector<set_group> m_set_groups;
};
}// namespace polos::rendering

#endif// POLOS_RENDERING_VK_DESCRIPTOR_POOL_HPP
