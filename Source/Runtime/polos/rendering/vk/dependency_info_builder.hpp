///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_VK_DEPENDENCY_INFO_BUILDER_HPP
#define POLOS_RENDERING_VK_DEPENDENCY_INFO_BUILDER_HPP

#include <vulkan/vulkan.h>

#include <cstddef>
#include <vector>

namespace polos::rendering
{

class dependency_info_builder;

class dependency_info
{
public:
    void update_buffer(std::size_t t_barrier_index, VkBuffer t_buffer);

    [[nodiscard]] auto get_info() const& -> VkDependencyInfo;
    [[nodiscard]] auto GetInfo() const&& -> VkDependencyInfo = delete;
private:
    friend class dependency_info_builder;

    VkDependencyFlags                   m_flags{};
    std::vector<VkMemoryBarrier2>       m_memory_barriers;
    std::vector<VkBufferMemoryBarrier2> m_buffer_barriers;
    std::vector<VkImageMemoryBarrier2>  m_image_barriers;
};

class dependency_info_builder
{
public:
    struct scope
    {
        VkPipelineStageFlags2 stages;
        VkAccessFlags2        access;
    };

    struct image_transition
    {
        VkImage                 image;
        VkImageLayout           old_layout;
        VkImageLayout           new_layout;
        VkImageSubresourceRange range;
    };

    auto set_flags(VkDependencyFlags t_flags) -> dependency_info_builder&;
    auto add_memory_barrier(scope t_source, scope t_destination) -> dependency_info_builder&;
    auto add_buffer_barrier(VkBuffer t_buffer, scope t_source, scope t_destination, VkDeviceSize t_offset = 0U, VkDeviceSize t_size = VK_WHOLE_SIZE)
        -> dependency_info_builder&;
    auto add_image_barrier(image_transition const& t_image, scope t_source, scope t_destination) -> dependency_info_builder&;

    [[nodiscard]] auto finalize() const& -> dependency_info;
    [[nodiscard]] auto finalize() && -> dependency_info;
private:
    dependency_info m_info;
};

}// namespace polos::rendering

#endif
