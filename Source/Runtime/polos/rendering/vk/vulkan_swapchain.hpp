///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_VULKAN_SWAPCHAIN_HPP
#define POLOS_RENDERING_VULKAN_SWAPCHAIN_HPP

#include "polos/platform/i_window_surface.hpp"
#include "polos/polos_api.hpp"
#include "polos/utils/error_code.hpp"

#include <vulkan/vulkan.h>

#include <limits>
#include <memory>
#include <vector>

namespace polos::rendering
{

class vulkan_device;
class image;


struct alignas(32) acquire_next_image_details// NOLINT
{
    VkSemaphore   semaphore{VK_NULL_HANDLE};
    VkFence       fence{VK_NULL_HANDLE};
    std::uint64_t timeout{std::numeric_limits<std::uint64_t>::max()};
};

class vulkan_swapchain
{
public:
    [[nodiscard]] static auto POLOS_API get() -> vulkan_swapchain&;

    struct alignas(128) creation_details// NOLINT
    {
        platform::framebuffer_size const& fremebuffer_size;

        std::vector<VkSurfaceFormatKHR> preferred_surface_formats;
        std::vector<VkPresentModeKHR>   preferred_present_modes;

        VkSurfaceTransformFlagsKHR transform_flags{0U};
    };

    vulkan_swapchain();
    ~vulkan_swapchain();

    vulkan_swapchain(vulkan_swapchain const&)            = delete;
    vulkan_swapchain(vulkan_swapchain&&)                 = delete;
    vulkan_swapchain& operator=(vulkan_swapchain const&) = delete;
    vulkan_swapchain& operator=(vulkan_swapchain&&)      = delete;

    auto create(creation_details const& t_details) -> result<void>;
    auto destroy() -> void;

    [[nodiscard]] auto get_surface_format() const -> VkSurfaceFormatKHR const&;
    [[nodiscard]] auto get_present_mode() const -> VkPresentModeKHR;
    [[nodiscard]] auto get_extent() const -> VkExtent2D const&;
    [[nodiscard]] auto get_extent_3d() const -> VkExtent3D const&;
    [[nodiscard]] auto get_scissor() const -> VkRect2D const&;
    [[nodiscard]] auto get_viewport() const -> VkViewport const&;
    [[nodiscard]] auto get_render_area() const -> VkRect2D const&;

    /// @brief Updates the current image on VK_SUCCESS and VK_SUBOPTIMAL_KHR.
    [[nodiscard]] auto acquire_next_image(acquire_next_image_details const& t_details) -> VkResult;
    [[nodiscard]] auto queue_present(VkSemaphore t_wait_semaphore) const -> VkResult;

    [[nodiscard]] auto get_current_image() const -> VkImage;
    [[nodiscard]] auto get_current_image_resource() const -> std::shared_ptr<image>;
    [[nodiscard]] auto get_current_image_index() const -> std::uint32_t;
    [[nodiscard]] auto get_current_image_view() const -> VkImageView;

    [[nodiscard]] auto get_image(std::uint32_t t_index) const -> VkImage;
    [[nodiscard]] auto get_image_view(std::uint32_t t_index) const -> VkImageView;
    [[nodiscard]] auto get_image_count() const -> std::uint32_t;
private:
    static vulkan_swapchain* s_instance;

    auto               setup_extent_and_viewport_(VkPhysicalDevice t_phys_device, platform::framebuffer_size const& t_frame_buffer) -> void;
    auto               select_format_and_mode_(std::vector<VkSurfaceFormatKHR> const& t_formats, std::vector<VkPresentModeKHR> const& t_modes) -> bool;
    [[nodiscard]] auto create_swapchain_handle_(VkSurfaceTransformFlagsKHR t_transform_flags) -> bool;
    auto               create_image_views_() -> result<void>;

    VkSwapchainKHR m_swapchain{VK_NULL_HANDLE};

    VkSurfaceKHR m_surface{VK_NULL_HANDLE};
    VkDevice     m_device{VK_NULL_HANDLE};
    VkQueue      m_gfx_queue{VK_NULL_HANDLE};

    VkSurfaceFormatKHR       m_surface_format;
    VkSurfaceCapabilitiesKHR m_surface_cap;
    VkPresentModeKHR         m_present_mode{};
    VkExtent2D               m_extent{};
    VkExtent3D               m_extent_3d{};
    VkRect2D                 m_scissor{};
    VkViewport               m_viewport{};
    VkRect2D                 m_render_area;

    std::uint32_t                       m_current_image{0U};
    std::uint32_t                       m_img_count{0U};
    std::vector<VkImage>                m_images;
    std::vector<std::shared_ptr<image>> m_image_resources;
    std::vector<VkImageView>            m_image_views;

    platform::i_window_surface const* m_window_surface{nullptr};
};

}// namespace polos::rendering

#endif// POLOS_RENDERING_VULKAN_SWAPCHAIN_HPP
