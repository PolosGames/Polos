///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_FRAME_TARGETS_HPP
#define POLOS_RENDERING_FRAME_TARGETS_HPP

#include "polos/rendering/resources/image.hpp"

#include <vulkan/vulkan.h>

#include <memory>

namespace polos::rendering
{

struct frame_targets
{
    std::unique_ptr<image> color_img;
    std::unique_ptr<image> depth_img;

    VkImageView color_img_view{VK_NULL_HANDLE};
    VkImageView depth_img_view{VK_NULL_HANDLE};
};

}// namespace polos::rendering

#endif// POLOS_RENDERING_FRAME_TARGETS_HPP
