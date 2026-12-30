///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_VULKAN_UTILS_HPP
#define POLOS_RENDERING_VULKAN_UTILS_HPP

#include <vulkan/vulkan.h>

#include <cstdint>
#include <span>
#include <type_traits>


namespace polos::rendering::util
{

auto create_image_view(VkImage t_image, VkFormat t_format, VkImageAspectFlags t_aspect_flags) -> VkImageView;

auto create_framebuffer(VkRenderPass t_r_pass, std::span<VkImageView> t_attachments, VkExtent2D const& t_extent) -> VkFramebuffer;

inline auto to_3d_extent(VkExtent2D const& t_extent) -> VkExtent3D
{
    return VkExtent3D{.width = t_extent.width, .height = t_extent.height, .depth = 1U};
}

}// namespace polos::rendering::util


template<typename T>
    requires std::is_integral_v<T>
inline constexpr auto to_vk_size(T const t_var) -> std::uint32_t
{
    return static_cast<std::uint32_t>(t_var);
}

constexpr bool operator==(VkExtent2D t_lhs, VkExtent2D t_rhs)
{
    return t_lhs.width == t_rhs.width && t_lhs.height == t_rhs.height;
}

constexpr bool operator!=(VkExtent2D t_lhs, VkExtent2D t_rhs)
{
    return !operator==(t_lhs, t_rhs);
}

constexpr bool operator==(VkExtent3D t_lhs, VkExtent3D t_rhs)
{
    return t_lhs.width == t_rhs.width && t_lhs.height == t_rhs.height && t_lhs.depth == t_rhs.depth;
}

constexpr bool operator!=(VkExtent3D t_lhs, VkExtent3D t_rhs)
{
    return !operator==(t_lhs, t_rhs);
}

constexpr VkExtent2D to_extent_2d(VkExtent3D t_src)
{
    return {
        .width  = t_src.width,
        .height = t_src.height,
    };
}

constexpr VkExtent3D to_extent_3d(VkExtent2D t_src)
{
    return {
        .width  = t_src.width,
        .height = t_src.height,
        .depth  = 1U,
    };
}

#endif// POLOS_RENDERING_VULKAN_UTILS_HPP
