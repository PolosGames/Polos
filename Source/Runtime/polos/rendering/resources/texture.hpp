///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_RESOURCES_TEXTURE_HPP
#define POLOS_RENDERING_RESOURCES_TEXTURE_HPP

#include "polos/rendering/common.hpp"
#include "polos/rendering/resources/image.hpp"

#include <vulkan/vulkan.h>

#include <memory>

namespace polos::rendering
{

struct sampler_details
{
    VkFilter             min_filter{VK_FILTER_LINEAR};
    VkFilter             mag_filter{VK_FILTER_LINEAR};
    VkSamplerMipmapMode  mipmap{VK_SAMPLER_MIPMAP_MODE_LINEAR};
    VkSamplerAddressMode address_mode_u{VK_SAMPLER_ADDRESS_MODE_REPEAT};
    VkSamplerAddressMode address_mode_v{VK_SAMPLER_ADDRESS_MODE_REPEAT};

    auto operator==(sampler_details const&) const -> bool = default;
};

struct texture
{
    resource_id     name;
    sampler_details details;
    texture_index   index{kDefaultTextureIndex};

    std::unique_ptr<image> image;
    VkImageView            view{VK_NULL_HANDLE};
    VkSampler              sampler{VK_NULL_HANDLE};

    [[nodiscard]] static auto create(resource_id t_name, std::unique_ptr<rendering::image> t_img, sampler_details const& t_details) -> std::unique_ptr<texture>;
};

}// namespace polos::rendering

#endif// POLOS_RENDERING_RESOURCES_TEXTURE_HPP
