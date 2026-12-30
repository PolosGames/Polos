///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_VK_DESCRIPTOR_POOL_BUILDER_HPP
#define POLOS_RENDERING_VK_DESCRIPTOR_POOL_BUILDER_HPP

#include "polos/rendering/vk/descriptor_pool.hpp"

#include <cstdint>
#include <deque>
#include <vector>

namespace polos::rendering
{

class descriptor_pool_builder
{
public:
    class set_definition
    {
    public:
        auto add_binding(VkDescriptorSetLayoutBinding t_binding) -> set_definition&;
        auto set_layout_flags(VkDescriptorSetLayoutCreateFlags t_flags) -> set_definition&;
        auto set_layout_next(void const* t_next) -> set_definition&;
        auto set_allocation_next(void const* t_next) -> set_definition&;
    private:
        friend class descriptor_pool_builder;

        std::vector<VkDescriptorSetLayoutBinding> m_bindings;
        std::uint32_t                             m_count{1U};
        VkDescriptorSetLayoutCreateFlags          m_layout_flags{0U};
        void const*                               m_layout_next{nullptr};
        void const*                               m_allocation_next{nullptr};
    };

    void set_flags(VkDescriptorPoolCreateFlags t_flags);
    void add_pool_size(VkDescriptorType t_type, std::uint32_t t_count);

    auto add_set(std::uint32_t t_count = 1U) -> set_definition&;

    [[nodiscard]] auto finalize() const -> descriptor_pool;
private:
    VkDescriptorPoolCreateFlags       m_flags{0U};
    std::vector<VkDescriptorPoolSize> m_pool_sizes;
    std::deque<set_definition>        m_sets;
};

}// namespace polos::rendering

#endif
