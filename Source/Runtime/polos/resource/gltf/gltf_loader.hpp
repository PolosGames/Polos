///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RESOURCE_GLTF_LOADER_HPP
#define POLOS_RESOURCE_GLTF_LOADER_HPP


#include "polos/rendering/resources/model.hpp"
#include "polos/rendering/resources/texture.hpp"
#include "polos/utils/pair.hpp"

#include <filesystem>
#include <memory>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace polos::resource::model
{

struct loaded_model
{
    struct material_texture
    {
        resource_id                image{0};
        rendering::sampler_details sampler{};
    };

    rendering::model                                                      model;
    std::vector<utils::pair<resource_id, rendering::mesh_primitive_data>> primitives;
    std::unordered_map<resource_id, material_texture>                     material_textures;
};

/// @return The model hierarchy and upload data, or nullptr if parsing or validation fails.
[[nodiscard]] auto load_gltf(std::filesystem::path const& t_path, std::string_view t_id = {}) -> std::unique_ptr<loaded_model>;

}// namespace polos::resource::model

#endif// POLOS_RESOURCE_GLTF_LOADER_HPP
