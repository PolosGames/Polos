///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_BUFFER_HPP
#define POLOS_RENDERING_BUFFER_HPP

#include <vk_mem_alloc.h>

#include <vulkan/vulkan.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <ranges>
#include <span>

namespace polos::rendering
{

enum class memory_residence : std::uint8_t
{
    kHost   = VMA_MEMORY_USAGE_AUTO_PREFER_HOST,
    kDevice = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE,

    kMax = 0x7F,
};

enum class host_access_flags : std::uint16_t
{
    kNone     = 0U,
    kSeqWrite = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT,
    kRandom   = VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT,
};

struct buffer_description
{
    VkDeviceSize       size{0U};
    VkBufferUsageFlags usage{0U};
    memory_residence   residence{memory_residence::kDevice};
    host_access_flags  host_access{host_access_flags::kNone};
    bool               persistently_mapped{true};
    bool               resizable{true};
};

class buffer
{
public:
    buffer(buffer&& t_other);
    buffer(buffer const&) = delete;

    ~buffer();

    auto operator=(buffer&& t_other) -> buffer&;
    auto operator=(buffer const&) -> buffer& = delete;

    /// @return The allocated buffer, or nullptr if allocation or mapping fails.
    /// @note Adds TRANSFER_SRC and TRANSFER_DST usage when tDesc.resizable is true.
    [[nodiscard]] static auto create(buffer_description const& t_desc) -> std::unique_ptr<buffer>;

    /// @brief Initialize a buffer through a temporary staging allocation. The upload completes before returning.
    /// @return Buffer, or nullptr if the data size differs from tDesc.size or upload fails.
    /// @note Adds TRANSFER_DST usage for the initial upload.
    [[nodiscard]] static auto create(buffer_description const& t_desc, std::span<std::byte const> t_initial_data) -> std::unique_ptr<buffer>;

    [[nodiscard]] static auto create_fixed_vertex_buffer(std::span<std::byte const> t_data) -> std::unique_ptr<buffer>;
    [[nodiscard]] static auto create_fixed_index_buffer(std::span<std::byte const> t_data) -> std::unique_ptr<buffer>;

    /// Preserves the common prefix and leaves newly added bytes uninitialized.
    /// Finish using the old buffer before resizing. A size change replaces the handle and mapping.
    /// Refresh descriptors that reference the old handle after a successful size change.
    /// Returns false for fixed-size buffers, a zero size, or an allocation or copy failure.
    [[nodiscard]] auto resize(VkDeviceSize t_size) -> bool;

    /// @brief Upload data into a buffer via a temporary staging allocation. The upload completes before returning.
    /// @note Requires TRANSFER_DST usage (enabled automatically when resizable is true).
    [[nodiscard]] auto upload(std::span<std::byte const> t_data, VkDeviceSize t_dst_offset = 0U) -> bool;

    /// @brief Copy data into gpu buffer
    /// @tparam T Data type
    /// @tparam C Contiguous container
    /// @param tData Any container that has contiguous memory and that can be moved into a std::span
    template<typename T, template<typename...> typename C>
        requires std::ranges::contiguous_range<C<T>>
    auto write(C<T> t_data) -> bool
    {
        std::span<T> data = t_data;
        return VK_SUCCESS == vmaCopyMemoryToAllocation(s_allocator, data.data(), allocation, 0U, data.size_bytes());
    }

    /// @brief Copy data into gpu buffer
    /// @param tBuffer Raw pointer to data to be copied.
    /// @param tSize Size in total bytes
    template<typename T>
    auto write(T* t_buffer, std::size_t t_size, size_t t_offset = 0U) -> bool
    {
        return VK_SUCCESS == vmaCopyMemoryToAllocation(s_allocator, t_buffer, allocation, t_offset, t_size);
    }

    static auto set_allocator(VmaAllocator t_allocator) -> void;

    VmaAllocation     allocation{VK_NULL_HANDLE};
    VkBuffer          buf{VK_NULL_HANDLE};
    memory_residence  residence{memory_residence::kDevice};
    host_access_flags host_access{host_access_flags::kNone};
    VkDeviceSize      size{0U};
    void*             mapping{nullptr};
private:
    friend class vulkan_device;

    buffer() = default;

    auto destroy_() -> void;
    auto swap_(buffer& t_other) -> void;

    VkBufferUsageFlags m_usage{0U};
    bool               m_resizable{false};

    static VmaAllocator s_allocator;
};

}// namespace polos::rendering

constexpr bool operator&(polos::rendering::host_access_flags t_lhs, polos::rendering::host_access_flags t_rhs)
{
    return 0U != (static_cast<std::uint16_t>(t_lhs) & static_cast<std::uint16_t>(t_rhs));
}

constexpr polos::rendering::host_access_flags operator|(polos::rendering::host_access_flags t_lhs, polos::rendering::host_access_flags t_rhs)
{
    return static_cast<polos::rendering::host_access_flags>(static_cast<std::uint16_t>(t_lhs) | static_cast<std::uint16_t>(t_rhs));
}

constexpr polos::rendering::host_access_flags& operator|=(polos::rendering::host_access_flags& t_lhs, polos::rendering::host_access_flags t_rhs)
{
    t_lhs = t_lhs | t_rhs;
    return t_lhs;
}

#endif// POLOS_RENDERING_BUFFER_HPP
