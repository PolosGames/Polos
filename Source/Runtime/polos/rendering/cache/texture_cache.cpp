///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/rendering/cache/texture_cache.hpp"

#include "polos/logging/log_macros.hpp"
#include "polos/rendering/common.hpp"
#include "polos/rendering/rendering_error_domain.hpp"
#include "polos/rendering/resources/image.hpp"
#include "polos/rendering/vk/descriptor_pool_builder.hpp"
#include "polos/rendering/vk/vulkan_device.hpp"

#include <utility>

namespace polos::rendering
{

namespace
{
inline constexpr uint32_t      kMaxBindlessTextures{4096U};
inline constexpr std::uint32_t kBindlessSetIndex{0U};
}// namespace

texture_cache* texture_cache::s_instance{nullptr};

auto texture_cache::get() -> texture_cache&
{
    return *s_instance;
}

texture_cache::texture_cache()
{
    s_instance = this;
}

texture_cache::~texture_cache()
{
    s_instance = nullptr;
}

auto texture_cache::create(creation_details const& /*t_details*/) -> result<void>
{
    {
        VkDescriptorBindingFlags const binding_flags = VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT | VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT;

        VkDescriptorSetLayoutBindingFlagsCreateInfo const binding_flags_info{
            .sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO,
            .pNext         = nullptr,
            .bindingCount  = 1U,
            .pBindingFlags = &binding_flags,
        };

        VkDescriptorSetLayoutBinding const bindless_binding{
            .binding            = 0U,
            .descriptorType     = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
            .descriptorCount    = kMaxBindlessTextures,
            .stageFlags         = VK_SHADER_STAGE_FRAGMENT_BIT,
            .pImmutableSamplers = nullptr,
        };

        descriptor_pool_builder builder;
        builder.set_flags(VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT);
        builder.add_pool_size(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, kMaxBindlessTextures);
        builder.add_set(1U)
            .add_binding(bindless_binding)
            .set_layout_flags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT)
            .set_layout_next(&binding_flags_info);

        m_bindless_pool = builder.finalize();
    }

    if (!add_texture(kDefaultTexture, {.width = 1U, .height = 1U}, kDefaultTextureRgba, sampler_details{}))
    {
        return error_type{rendering_errc::kFailedCreateDefaultTexture};
    }

    return {};
}

auto texture_cache::add_texture(resource_id const t_id, VkExtent2D const t_extent, std::span<std::uint8_t const> t_pixels, sampler_details const& t_details)
    -> bool
{
    if (auto const* texture = get_texture(t_id))
    {
        return texture->details == t_details;
    }

    if (m_textures.size() >= kMaxBindlessTextures)
    {
        LogError("Bindless texture cache capacity ({}) exceeded", kMaxBindlessTextures);
        return false;
    }

    constexpr VkFormat kFormat{VK_FORMAT_R8G8B8A8_SRGB};
    auto               image = image::create(
        image_description{
            .extent       = VkExtent3D{.width = t_extent.width, .height = t_extent.height, .depth = 1U},
            .format       = kFormat,
            .usage        = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
            .mip_levels   = 1U,
            .array_layers = 1U,
            .samples      = VK_SAMPLE_COUNT_1_BIT,
        },
        kFormat, t_pixels);
    if (image == nullptr)
    {
        LogError("Could not create a GPU image for texture '{}'.", t_id);
        return false;
    }

    auto texture = texture::create(t_id, std::move(image), t_details);
    if (texture == nullptr)
    {
        return false;
    }

    texture->index   = static_cast<texture_index>(m_textures.size());
    auto const entry = m_textures.emplace(t_id, std::move(texture)).first;
    write_bindless_descriptor_(entry->second->index, *entry->second);
    return true;
}

auto texture_cache::get_texture(resource_id const t_id) const -> texture const*
{
    auto const found = m_textures.find(t_id);
    return found != m_textures.end() ? found->second.get() : nullptr;
}

auto texture_cache::get_texture_index(resource_id const t_id) const -> texture_index
{
    auto const* texture = get_texture(t_id);
    return texture != nullptr ? texture->index : kDefaultTextureIndex;
}

auto texture_cache::get_bindless_set_layout() -> VkDescriptorSetLayout
{
    return m_bindless_pool.get_set_layout_at_index(kBindlessSetIndex);
}

auto texture_cache::get_bindless_descriptor_set() -> VkDescriptorSet
{
    return m_bindless_pool.get_set_handle(kBindlessSetIndex);
}

auto texture_cache::write_bindless_descriptor_(texture_index const t_index, texture const& t_texture) -> void
{
    VkDescriptorImageInfo const image_info{
        .sampler     = t_texture.sampler,
        .imageView   = t_texture.view,
        .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
    };

    m_bindless_pool.update_image(kBindlessSetIndex, 0U, t_index, image_info);
}

auto texture_cache::destroy() -> void
{
    m_bindless_pool = descriptor_pool{};

    VkDevice device = vulkan_device::get().logi_device;
    for (auto const& [_, texture] : m_textures)
    {
        vkDestroyImageView(device, texture->view, nullptr);
        vkDestroySampler(device, texture->sampler, nullptr);
    }
    m_textures.clear();
}

}// namespace polos::rendering
