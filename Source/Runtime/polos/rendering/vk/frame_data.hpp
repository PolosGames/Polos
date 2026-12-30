///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_FRAME_DATA_HPP
#define POLOS_RENDERING_FRAME_DATA_HPP

#include "polos/rendering/vk/command_buffer.hpp"

#include <vulkan/vulkan.h>

#include <cstdint>
#include <memory>

namespace polos::rendering
{

class image;

struct frame_data
{
    std::uint32_t          frame_slot{0U};
    std::uint32_t          sc_image_index{0U};// To test if we got a sc image
    command_buffer         current_cmd_buf;
    std::shared_ptr<image> sc_image{nullptr};
    VkImageView            sc_image_view{VK_NULL_HANDLE};
};

}// namespace polos::rendering

#endif// POLOS_RENDERING_FRAME_DATA_HPP
