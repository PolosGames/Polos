///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_CACHE_TEXTURE_CACHE_HPP
#define POLOS_RENDERING_CACHE_TEXTURE_CACHE_HPP

#include "polos/polos_api.hpp"
#include "polos/rendering/resources/texture.hpp"
#include "polos/rendering/vk/descriptor_pool.hpp"
#include "polos/utils/error_code.hpp"

#include <vulkan/vulkan.h>

#include <unordered_map>

namespace polos::rendering
{

class POLOS_API texture_cache
{
public:
    [[nodiscard]] static auto get() -> texture_cache&;

    struct creation_details
    {
    };

    texture_cache();
    ~texture_cache();

    texture_cache(texture_cache const&)                    = delete;
    auto operator=(texture_cache const&) -> texture_cache& = delete;
    texture_cache(texture_cache&&)                         = delete;
    auto operator=(texture_cache&&) -> texture_cache&      = delete;

    auto create(creation_details const&) -> result<void>;
    auto destroy() -> void;

    [[nodiscard]] auto add_texture(resource_id t_id, VkExtent2D t_extent, std::span<std::uint8_t const> t_pixels, sampler_details const& t_details) -> bool;
    [[nodiscard]] auto get_texture(resource_id t_id) const -> texture const*;
    [[nodiscard]] auto get_texture_index(resource_id t_id) const -> texture_index;

    [[nodiscard]] auto get_bindless_set_layout() -> VkDescriptorSetLayout;
    [[nodiscard]] auto get_bindless_descriptor_set() -> VkDescriptorSet;
private:
    friend class render_compositor;

    auto write_bindless_descriptor_(texture_index t_index, texture const& t_texture) -> void;

    static texture_cache* s_instance;

    std::unordered_map<resource_id, std::unique_ptr<texture>> m_textures;

    descriptor_pool m_bindless_pool;
};

}// namespace polos::rendering

#endif// POLOS_RENDERING_CACHE_TEXTURE_CACHE_HPP
