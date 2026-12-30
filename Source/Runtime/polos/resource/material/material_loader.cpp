///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/resource/material/material_loader.hpp"

#include "polos/logging/log_macros.hpp"
#include "polos/utils/string_map.hpp"
#include "polos/utils/yaml_read.hpp"

#include <array>
#include <fstream>

namespace polos::resource::material
{
auto load_material(std::filesystem::path const& t_path) -> std::optional<rendering::material>
{
    std::ifstream file(t_path);
    if (!file)
    {
        LogError("Could not open material descriptor: {}", t_path.string());
        return std::nullopt;
    }

    auto const tree          = utils::yaml::parse(file);
    auto const material_yaml = tree.crootref();

    auto const color   = utils::yaml::read_array(utils::yaml::find(material_yaml, "baseColorFactor"), std::array{1.0F, 1.0F, 1.0F, 1.0F});
    auto const texture = utils::yaml::scalar(utils::yaml::find(material_yaml, "baseColorTexture"));

    return rendering::material{
        .base_color_factor  = glm::vec4(color[0], color[1], color[2], color[3]),
        .base_color_texture = texture.empty() ? rendering::kDefaultTexture : utils::register_string(texture),
        .tiling_factor      = utils::yaml::read(utils::yaml::find(material_yaml, "tilingFactor"), rendering::kDefaultTilingFactor),
    };
}
}// namespace polos::resource::material
