///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/resource/gltf/gltf_loader.hpp"

#include "polos/logging/log_macros.hpp"
#include "polos/rendering/common.hpp"
#include "polos/utils/constexpr_map.hpp"
#include "polos/utils/pair.hpp"
#include "polos/utils/string_map.hpp"
#include "polos/utils/yaml_read.hpp"

#include <fastgltf/core.hpp>
#include <fastgltf/glm_element_traits.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <format>
#include <fstream>
#include <limits>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <variant>
#include <vector>

namespace polos::resource::model
{

namespace
{
// Reuse the parser across loads on the same worker. Its parse state is thread-local.
thread_local fastgltf::Parser g_parser;

using fastgltf::AccessorType;
using fastgltf::ComponentType;
using rendering::aabb;
using rendering::mesh;
using rendering::mesh_primitive_data;
using rendering::mesh_vertex;
using rendering::node;
using namespace std::string_view_literals;

auto has_accessor_data(fastgltf::Asset const& t_asset, fastgltf::Accessor const& t_accessor) -> bool
{
    if (!t_accessor.bufferViewIndex)
    {
        return false;
    }
    if (t_accessor.sparse)
    {
        return false;
    }
    if (fastgltf::validateAccessorBounds(t_asset, t_accessor) != fastgltf::Error::None)
    {
        return false;
    }

    auto const& view = t_asset.bufferViews[*t_accessor.bufferViewIndex];
    auto const& data = t_asset.buffers[view.bufferIndex].data;
    return std::holds_alternative<fastgltf::sources::Array>(data) || std::holds_alternative<fastgltf::sources::Vector>(data) ||
           std::holds_alternative<fastgltf::sources::ByteView>(data);
}

template<auto Member>
using vertex_member = std::integral_constant<decltype(Member), Member>;

template<auto Member, typename Element>
auto read_attribute(fastgltf::Asset const& t_asset, fastgltf::Accessor const& t_accessor, std::span<mesh_vertex> t_vertices) -> bool
{
    if (t_accessor.type != fastgltf::ElementTraits<Element>::type)
    {
        return false;
    }

    constexpr bool kIsTexCoord = std::is_same_v<vertex_member<Member>, vertex_member<&mesh_vertex::tex_coord>>;
    constexpr bool kIsColor    = std::is_same_v<vertex_member<Member>, vertex_member<&mesh_vertex::color>>;
    if (t_accessor.normalized)
    {
        constexpr bool kSupportsNormalized = kIsTexCoord || kIsColor;
        if (!kSupportsNormalized)
        {
            return false;
        }

        bool const is_unsigned = t_accessor.componentType == ComponentType::UnsignedByte || t_accessor.componentType == ComponentType::UnsignedShort;
        if (!is_unsigned)
        {
            return false;
        }
    }
    else if (t_accessor.componentType != ComponentType::Float)
    {
        return false;
    }

    fastgltf::iterateAccessorWithIndex<Element>(t_asset, t_accessor, [&](Element t_value, size_t t_index) {
        if constexpr (kIsTexCoord)
        {
            t_vertices[t_index].tex_coord = {t_value.x, 1.0F - t_value.y};
        }
        else if constexpr (kIsColor && std::is_same_v<Element, glm::vec3>)
        {
            t_vertices[t_index].color = glm::vec4(t_value, 1.0F);
        }
        else
        {
            t_vertices[t_index].*Member = t_value;
        }
    });
    return true;
}

auto read_color(fastgltf::Asset const& t_asset, fastgltf::Accessor const& t_accessor, std::span<mesh_vertex> t_vertices) -> bool
{
    if (t_accessor.type == AccessorType::Vec3)
    {
        return read_attribute<&mesh_vertex::color, glm::vec3>(t_asset, t_accessor, t_vertices);
    }
    return read_attribute<&mesh_vertex::color, glm::vec4>(t_asset, t_accessor, t_vertices);
}

inline constexpr utils::constexpr_map kAttribReaders(
    std::array{
        utils::pair("POSITION"sv, &read_attribute<&mesh_vertex::position, glm::vec3>),
        utils::pair("NORMAL"sv, &read_attribute<&mesh_vertex::normal, glm::vec3>),
        utils::pair("TANGENT"sv, &read_attribute<&mesh_vertex::tangent, glm::vec4>),
        utils::pair("TEXCOORD_0"sv, &read_attribute<&mesh_vertex::tex_coord, glm::vec2>),
        utils::pair("COLOR_0"sv, &read_color),
    });

auto read_indices(fastgltf::Asset const& t_asset, fastgltf::Primitive const& t_primitive, mesh_primitive_data& t_target) -> bool
{
    if (!t_primitive.indicesAccessor)
    {
        return false;
    }
    if (*t_primitive.indicesAccessor >= t_asset.accessors.size())
    {
        return false;
    }

    auto const& accessor = t_asset.accessors[*t_primitive.indicesAccessor];
    if (accessor.type != AccessorType::Scalar)
    {
        return false;
    }
    if (accessor.normalized)
    {
        return false;
    }
    if (accessor.count % 3U != 0)
    {
        return false;
    }

    bool const is_unsigned = accessor.componentType == ComponentType::UnsignedByte || accessor.componentType == ComponentType::UnsignedShort ||
                             accessor.componentType == ComponentType::UnsignedInt;
    if (!is_unsigned)
    {
        return false;
    }
    if (!has_accessor_data(t_asset, accessor))
    {
        return false;
    }

    auto const& view = t_asset.bufferViews[*accessor.bufferViewIndex];
    if (view.byteStride)
    {
        return false;
    }

    t_target.primitive_indices.resize(accessor.count);
    fastgltf::copyFromAccessor<std::uint32_t>(t_asset, accessor, t_target.primitive_indices.data());
    return std::ranges::all_of(t_target.primitive_indices, [&](std::uint32_t t_index) {
        return t_index < t_target.primitive_vertices.size();
    });
}

auto read_position_bound(fastgltf::AccessorBoundsArray const& t_bound) -> glm::vec3
{
    auto const* values = t_bound.data<double>();
    return glm::vec3(static_cast<float>(values[0]), static_cast<float>(values[1]), static_cast<float>(values[2]));
}

auto to_address_mode(fastgltf::Wrap t_wrap) -> VkSamplerAddressMode
{
    switch (t_wrap)
    {
        case fastgltf::Wrap::ClampToEdge: return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        case fastgltf::Wrap::MirroredRepeat: return VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT;
        case fastgltf::Wrap::Repeat: return VK_SAMPLER_ADDRESS_MODE_REPEAT;
    }
    return VK_SAMPLER_ADDRESS_MODE_REPEAT;
}

auto read_sampler(fastgltf::Sampler const& t_sampler) -> rendering::sampler_details
{
    using fastgltf::Filter;
    auto const min         = t_sampler.minFilter.value_or(Filter::LinearMipMapLinear);
    bool const nearest_min = min == Filter::Nearest || min == Filter::NearestMipMapNearest || min == Filter::NearestMipMapLinear;
    bool const nearest_mip = min == Filter::NearestMipMapNearest || min == Filter::LinearMipMapNearest;

    return {
        .min_filter     = nearest_min ? VK_FILTER_NEAREST : VK_FILTER_LINEAR,
        .mag_filter     = t_sampler.magFilter == Filter::Nearest ? VK_FILTER_NEAREST : VK_FILTER_LINEAR,
        .mipmap         = nearest_mip ? VK_SAMPLER_MIPMAP_MODE_NEAREST : VK_SAMPLER_MIPMAP_MODE_LINEAR,
        .address_mode_u = to_address_mode(t_sampler.wrapS),
        .address_mode_v = to_address_mode(t_sampler.wrapT),
    };
}

auto read_material_textures(fastgltf::Asset const& t_asset, std::span<resource_id const> t_materials, loaded_model& t_model) -> bool
{
    for (std::size_t i{0U}; i < t_materials.size(); ++i)
    {
        auto const& base_color = t_asset.materials[i].pbrData.baseColorTexture;
        if (!base_color)
        {
            continue;
        }
        if (base_color->textureIndex >= t_asset.textures.size())
        {
            return false;
        }

        auto const& texture = t_asset.textures[base_color->textureIndex];
        if ((texture.imageIndex && *texture.imageIndex >= t_asset.images.size()) || (texture.samplerIndex && *texture.samplerIndex >= t_asset.samplers.size()))
        {
            return false;
        }

        loaded_model::material_texture binding{.image = 0, .sampler = rendering::sampler_details{}};
        if (texture.imageIndex)
        {
            auto const& image = t_asset.images[*texture.imageIndex];
            if (auto const* uri = std::get_if<fastgltf::sources::URI>(&image.data))
            {
                // The preprocessor uses the image file stem for the catalog ID.
                auto const name = std::filesystem::path(std::string_view(uri->uri->path())).stem().string();
                binding.image   = utils::register_string("texture." + name);
            }
        }
        if (texture.samplerIndex)
        {
            binding.sampler = read_sampler(t_asset.samplers[*texture.samplerIndex]);
        }
        t_model.material_textures.emplace(t_materials[i], binding);
    }
    return true;
}

auto process_mesh(
    fastgltf::Asset const&       t_asset,
    mesh&                        t_target,
    std::string_view             t_mesh_id,
    loaded_model&                t_model,
    fastgltf::Mesh const&        t_input,
    std::span<resource_id const> t_materials) -> bool
{
    if (t_input.primitives.empty())
    {
        return false;
    }

    t_target.primitives.reserve(t_input.primitives.size());
    t_target.bounds.min = glm::vec3(std::numeric_limits<float>::infinity());
    t_target.bounds.max = -t_target.bounds.min;

    for (size_t i{0U}; i < t_input.primitives.size(); ++i)
    {
        mesh_primitive_data mesh_prim{
            .name = t_target.name + "." + std::to_string(i),
        };
        fastgltf::Primitive const& primitive = t_input.primitives[i];

        if (primitive.type != fastgltf::PrimitiveType::Triangles)
        {
            return false;
        }

        auto const position = primitive.findAttribute("POSITION");
        if (position == primitive.attributes.end())
        {
            return false;
        }
        if (position->accessorIndex >= t_asset.accessors.size())
        {
            return false;
        }

        auto const& positions = t_asset.accessors[position->accessorIndex];
        if (!has_accessor_data(t_asset, positions))
        {
            return false;
        }
        if (!positions.min || !positions.max)
        {
            LogError("Missing POSITION bounds for {}", t_target.name);
            return false;
        }

        if (primitive.materialIndex)
        {
            if (*primitive.materialIndex >= t_materials.size())
            {
                return false;
            }
            // The preprocessor writes the material IDs in glTF material order.
            mesh_prim.material = t_materials[*primitive.materialIndex];
        }

        mesh_prim.primitive_vertices.resize(positions.count);
        for (auto const& attribute : primitive.attributes)
        {
            auto const reader = kAttribReaders[std::string_view(attribute.name)];
            if (!reader)
            {
                continue;
            }
            if (attribute.accessorIndex >= t_asset.accessors.size())
            {
                return false;
            }

            auto const& accessor = t_asset.accessors[attribute.accessorIndex];
            if (accessor.count != positions.count)
            {
                LogError("{} vertex count differs from POSITION for {}", attribute.name, mesh_prim.name);
                return false;
            }
            if (!has_accessor_data(t_asset, accessor))
            {
                LogError("Invalid {} accessor data for {}", attribute.name, mesh_prim.name);
                return false;
            }
            if (!(*reader)(t_asset, accessor, mesh_prim.primitive_vertices))
            {
                LogError("Unsupported {} accessor format for {}", attribute.name, mesh_prim.name);
                return false;
            }
        }

        if (!read_indices(t_asset, primitive, mesh_prim))
        {
            LogError("Invalid index accessor for {}", mesh_prim.name);
            return false;
        }

        mesh_prim.bounds = aabb{
            .max = read_position_bound(*positions.max),
            .min = read_position_bound(*positions.min),
        };
        t_target.bounds.min = glm::min(t_target.bounds.min, mesh_prim.bounds->min);
        t_target.bounds.max = glm::max(t_target.bounds.max, mesh_prim.bounds->max);

        auto const id = utils::register_string(std::format("{}.{}", t_mesh_id, i));
        t_target.primitives.push_back(id);
        t_model.primitives.push_back({.first = id, .second = std::move(mesh_prim)});
    }

    return true;
}
}// namespace

auto load_gltf(std::filesystem::path const& t_path, std::string_view t_id) -> std::unique_ptr<loaded_model>
{
    std::ifstream file(t_path);
    if (!file)
    {
        LogError("Could not open model descriptor: {}", t_path.string());
        return nullptr;
    }

    auto const        tree       = utils::yaml::parse(file);
    auto const        model_yaml = tree.crootref();
    auto const        id         = utils::yaml::scalar(utils::yaml::find(model_yaml, "id"));
    std::string const model_name{id.substr(id.find('.') + 1U)};
    // Model descriptors live in Resources/Models. Their paths are relative to Resources.
    auto const path = t_path.parent_path().parent_path() / utils::yaml::scalar(utils::yaml::find(model_yaml, "path"));

    auto data = fastgltf::GltfDataBuffer::FromPath(path);
    if (data.has_error())
    {
        LogError("Could not read model file {}: {}", path.string(), fastgltf::getErrorMessage(data.error()));
        return nullptr;
    }

    auto asset_res = g_parser.loadGltf(
        data.get(), path.parent_path(),
        fastgltf::Options::LoadExternalBuffers | fastgltf::Options::GenerateMeshIndices | fastgltf::Options::DecomposeNodeMatrices);
    if (asset_res.has_error())
    {
        LogError("Could not parse model file {}: {}", path.string(), fastgltf::getErrorMessage(asset_res.error()));
        return nullptr;
    }

    fastgltf::Asset const& asset = asset_res.get();

#if !defined(NDEBUG)
    if (auto res = fastgltf::validate(asset); res != fastgltf::Error::None)
    {
        LogError("Invalid model {}: {}", model_name, fastgltf::getErrorMessage(res));
        return nullptr;
    }
#endif

    std::vector<resource_id> materials;
    auto const               mat_seq = utils::yaml::find(model_yaml, "materials");
    if (mat_seq.readable() && mat_seq.is_seq())
    {
        materials.reserve(mat_seq.num_children());
        for (auto material : mat_seq.children())
        {
            materials.push_back(utils::register_string(utils::yaml::scalar(utils::yaml::find(material, "id"))));
        }
    }

    auto  loaded = std::make_unique<loaded_model>();
    auto& model  = loaded->model;
    model.name   = model_name;
    if (materials.size() > asset.materials.size() || !read_material_textures(asset, materials, *loaded))
    {
        LogError("Invalid material texture references in {}", model_name);
        return nullptr;
    }
    model.meshes.resize(asset.meshes.size());

    for (size_t i{0U}; i < asset.meshes.size(); ++i)
    {
        auto const& input = asset.meshes[i];
        auto&       mesh  = model.meshes[i];
        mesh.name         = input.name.empty() ? "mesh." + model_name + std::to_string(i) : "mesh." + std::string(input.name);

        auto const mesh_id = std::format("{}.mesh.{}", t_id.empty() ? std::string_view(id) : t_id, i);
        if (!process_mesh(asset, mesh, mesh_id, *loaded, input, materials))
        {
            LogError("Could not process mesh {} in {}", mesh.name, model_name);
            return nullptr;
        }
    }

    model.nodes.reserve(asset.nodes.size());
    std::vector<bool> has_parent(asset.nodes.size(), false);
    for (auto const& input : asset.nodes)
    {
        auto const& trs = std::get<fastgltf::TRS>(input.transform);
        node        node_out{
            .name       = input.name,
            .position   = {trs.translation[0], trs.translation[1], trs.translation[2]},
            .rotation   = {trs.rotation[3], trs.rotation[0], trs.rotation[1], trs.rotation[2]},
            .scale      = trs.scale[0],
            .mesh_index = std::nullopt,
            .children   = input.children,
        };
        if (input.meshIndex)
        {
            node_out.mesh_index = *input.meshIndex;
        }
        for (auto const child : input.children)
        {
            has_parent[child] = true;
        }
        model.nodes.push_back(std::move(node_out));
    }

    if (!asset.scenes.empty())
    {
        auto const scene_index = asset.defaultScene.value_or(0U);
        model.root_nodes       = asset.scenes[scene_index].nodeIndices;
    }
    else
    {
        for (std::size_t i = 0U; i < has_parent.size(); ++i)
        {
            if (!has_parent[i])
            {
                model.root_nodes.push_back(i);
            }
        }
    }

    return loaded;
}

}// namespace polos::resource::model
