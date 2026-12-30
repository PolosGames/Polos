///
/// Copyright (c) 2026 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_VK_DESCRIPTOR_SET_HPP
#define POLOS_RENDERING_VK_DESCRIPTOR_SET_HPP

#include <vulkan/vulkan.h>

#include <cstddef>
#include <vector>

namespace polos::rendering
{

class descriptor_set
{
    friend class descriptor_pool;

    descriptor_set(VkDescriptorSet t_handle, std::size_t t_binding_count)
        : m_handle{t_handle},
          m_buffer_bindings(t_binding_count)
    {}

    VkDescriptorSet                     m_handle{VK_NULL_HANDLE};
    std::vector<VkDescriptorBufferInfo> m_buffer_bindings;
};

}// namespace polos::rendering

#endif// POLOS_RENDERING_VK_DESCRIPTOR_SET_HPP
