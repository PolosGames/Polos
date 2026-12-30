///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/resource/image/image_loader.hpp"

#include "polos/logging/log_macros.hpp"
#include "polos/rendering/resources/image_data.hpp"

#include <stb_image.h>

#include <limits>
#include <utility>

namespace polos::resource::image
{
namespace
{
constexpr std::int32_t kOutputComponents{4};

auto make_image(std::uint8_t* t_pixels, std::int32_t t_width, std::int32_t t_height) -> std::shared_ptr<rendering::image_data>
{
    auto const img_size = static_cast<std::size_t>(t_width) * static_cast<std::size_t>(t_height) * kOutputComponents;
    return std::shared_ptr<rendering::image_data>(
        new rendering::image_data{
            .width      = t_width,
            .height     = t_height,
            .components = kOutputComponents,
            .data       = std::span<std::uint8_t>(t_pixels, img_size),
        },
        [](rendering::image_data* t_ptr) -> void {
            stbi_image_free(t_ptr->data.data());
            delete t_ptr;
        });
}
}// namespace

auto load_image(std::filesystem::path const& t_path) -> std::shared_ptr<rendering::image_data>
{
    std::int32_t width{0};
    std::int32_t height{0};
    std::int32_t source_components{0};
    auto const   path_utf8 = t_path.u8string();
    auto const*  path      = reinterpret_cast<char const*>(path_utf8.c_str());
    if (1U != stbi_info(path, &width, &height, &source_components))
    {
        LogError("Could not read image information for '{}': {}", path, stbi_failure_reason());
        return nullptr;
    }

    stbi_set_flip_vertically_on_load_thread(1);
    std::uint8_t* pixels = stbi_load(path, &width, &height, &source_components, kOutputComponents);
    if (nullptr == pixels)
    {
        LogError("Could not decode image '{}': {}", path, stbi_failure_reason());
        return nullptr;
    }

    return make_image(pixels, width, height);
}

auto load_image(std::span<std::byte const> t_data) -> std::shared_ptr<rendering::image_data>
{
    if (t_data.empty() || std::cmp_greater(t_data.size(), std::numeric_limits<int>::max()))
    {
        LogError("Encoded image data is empty or exceeds the decoder's size limit.");
        return nullptr;
    }

    std::int32_t width{0};
    std::int32_t height{0};
    std::int32_t source_components{0};
    stbi_set_flip_vertically_on_load_thread(1);
    auto* pixels = stbi_load_from_memory(
        reinterpret_cast<stbi_uc const*>(t_data.data()), static_cast<int>(t_data.size()), &width, &height, &source_components, kOutputComponents);
    if (pixels == nullptr)
    {
        LogError("Could not decode image data: {}", stbi_failure_reason());
        return nullptr;
    }

    return make_image(pixels, width, height);
}

}// namespace polos::resource::image
