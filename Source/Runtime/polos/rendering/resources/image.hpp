///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_IMAGE_HPP
#define POLOS_RENDERING_IMAGE_HPP

#include <vk_mem_alloc.h>

#include <vulkan/vulkan.h>

#include <cstdint>
#include <memory>
#include <span>

namespace polos::rendering
{

class command_buffer;

struct image_description
{
    VkExtent3D            extent{.width = 0U, .height = 0U, .depth = 1U};
    VkFormat              format{VK_FORMAT_UNDEFINED};
    VkImageUsageFlags     usage{0U};
    std::uint32_t         mip_levels{1U};
    std::uint32_t         array_layers{1U};
    VkSampleCountFlagBits samples{VK_SAMPLE_COUNT_1_BIT};
};

struct image_use
{
    VkImageLayout        layout{VK_IMAGE_LAYOUT_UNDEFINED};
    VkPipelineStageFlags stages{VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT};
    VkAccessFlags        accesses{0U};

    /// Defaults for layouts
    [[nodiscard]] static auto for_layout(VkImageLayout t_layout) -> image_use;
};

class buffer;

class image
{
public:
    ~image();
    image(image&& t_other);
    auto operator=(image&& t_other) -> image&;

    image(image const&)                    = delete;
    auto operator=(image const&) -> image& = delete;

    /// @brief Creates Image instance with an owning VkImage.
    /// @param tDesc parameters for creating a VkImage
    /// @return The allocated image, or nullptr if allocation fails.
    [[nodiscard]] static auto create(image_description const& t_desc) -> std::unique_ptr<image>;

    /// @brief Synchronously uploads tightly packed pixels and transitions to shader-read-only layout.
    /// @param tDesc Nonzero extent, one mip, one layer, one sample, TRANSFER_DST | SAMPLED usage.
    /// @param tFormat Format of the tPixelData array
    /// @param tPixelData At least width * height * depth * texel-size bytes, in the specified VkFormat.
    /// @return The uploaded image, or nullptr for invalid input or allocation/upload failure.
    [[nodiscard]] static auto create(image_description const& t_desc, VkFormat t_format, std::span<std::uint8_t const> t_pixel_data) -> std::unique_ptr<image>;

    /// @brief Creates Image without owning the VkImage
    /// @param tImg VkImage to hold for operations.
    /// @return The image wrapper, or nullptr if tImg is VK_NULL_HANDLE.
    [[nodiscard]] static auto create(image_description const& t_desc, VkImage t_img, image_use t_initial_use = {}) -> std::unique_ptr<image>;

    /// @brief Records a image barrier outside
    /// Callers must submit that order on the same queue.
    /// @param tCmdBuf Command buffer to record into
    /// @param tNewUse Precise image usage in the new layout
    auto change_layout(command_buffer& t_cmd_buf, image_use t_new_use) -> void;

    /// @brief Records a image barrier outside
    /// Callers must submit that order on the same queue.
    /// @param tCmdBuf Command buffer to record into
    /// @param tNewLayout Assume correct pipeline stage and access masks for the layout
    auto change_layout(command_buffer& t_cmd_buf, VkImageLayout t_new_layout) -> void;

    auto blit_from(command_buffer& t_cmd_buf, image& t_blit_src) -> void;
    auto blit_from(command_buffer& t_cmd_buf, buffer& t_blit_src) -> void;

    /// Track an implicit render-pass transition or externally recorded image use. No barrier.
    auto               set_use(image_use t_use) -> void;
    [[nodiscard]] auto get_use() const -> image_use;

    static auto set_allocator(VmaAllocator t_allocator) -> void;

    VmaAllocation           allocation{VK_NULL_HANDLE};
    VkImage                 img{VK_NULL_HANDLE};
    VkExtent3D              extent{.width = 0U, .height = 0U, .depth = 1U};
    VkFormat                format{VK_FORMAT_UNDEFINED};
    VkImageSubresourceRange subresource_range{};
private:
    image() = default;

    auto destroy_() -> void;
    auto swap_(image& t_other) -> void;

    static VmaAllocator s_allocator;

    image_use m_current_use{};
    bool      m_owns_image{false};
};

}// namespace polos::rendering

#endif// POLOS_RENDERING_IMAGE_HPP
