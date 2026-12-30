///
/// Copyright (c) 2026 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/resource/resource_manager.hpp"

#include "polos/filesystem/file_manip.hpp"
#include "polos/logging/log_macros.hpp"
#include "polos/rendering/cache/material_cache.hpp"
#include "polos/rendering/cache/mesh_cache.hpp"
#include "polos/rendering/cache/model_cache.hpp"
#include "polos/rendering/cache/texture_cache.hpp"
#include "polos/rendering/resources/image_data.hpp"
#include "polos/resource/gltf/gltf_loader.hpp"
#include "polos/resource/image/image_loader.hpp"
#include "polos/resource/material/material_loader.hpp"
#include "polos/utils/assert.hpp"
#include "polos/utils/string_map.hpp"
#include "polos/utils/yaml_read.hpp"

#include <cstdlib>
#include <format>
#include <fstream>
#include <string>
#include <system_error>
#include <tuple>
#include <unordered_set>
#include <utility>
#include <vector>

#if defined(_WIN32)
#    ifndef NOMINMAX
#        define NOMINMAX
#    endif
#    include <windows.h>
#    undef LoadImage
#endif

namespace polos::resource
{
using std::filesystem::path;

namespace
{

auto executable_resource_root() -> std::filesystem::path
{
#if defined(_WIN32)
    std::wstring buffer(256, L'\0');
    while (true)
    {
        auto const length = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
        if (length == 0)
            break;
        if (length < buffer.size())
            return std::filesystem::path(buffer.substr(0, length)).parent_path() / "Resources";
        buffer.resize(buffer.size() * 2);
    }
#elif defined(__linux__)
    std::error_code error;
    auto            path = std::filesystem::read_symlink("/proc/self/exe", error);
    if (!error)
    {
        return path.parent_path() / "Resources";
    }
#endif
    LogCritical("Cannot load resource catalog: Could not determine executable directory");
    logging::flush_logger(LOG_CTX_POLOS);
    std::abort();
}
}// namespace

resource_manager::resource_manager()
    : resource_manager(executable_resource_root())
{}

resource_manager::resource_manager(path t_resource_root)
    : m_root(std::move(t_resource_root))
{}

resource_manager::~resource_manager() = default;

auto resource_manager::get() -> resource_manager&
{
    static resource_manager s_instance;
    return s_instance;
}

auto resource_manager::root() const -> std::filesystem::path const&
{
    return m_root;
}

auto resource_manager::load_catalog() -> void
{
    PL_ASSERT(!m_root.empty(), "Resources directory is unavailable.");

    auto const    catalog = m_root / "resources.yaml";
    std::ifstream file(catalog);
    PL_ASSERT(file.is_open(), "Could not open resource catalog: {}", catalog.string());
    auto const resources = utils::yaml::parse(file);
    auto const entries   = utils::yaml::find(resources.crootref(), "resources");
    PL_ASSERT(entries.readable() && entries.is_seq(), "Missing resource sequence in {}", catalog.string());

    std::unordered_set<resource_id>             ids;
    std::unordered_map<resource_id, path>       texture_paths;
    std::vector<utils::pair<resource_id, path>> materials;
    std::vector<utils::pair<resource_id, path>> models;

    for (auto entry : entries.children())
    {
        auto const name          = utils::yaml::scalar(utils::yaml::find(entry, "id"));
        auto const relative_path = utils::yaml::scalar(utils::yaml::find(entry, "path"));
        PL_ASSERT(!name.empty() && !relative_path.empty(), "Missing ID or path in {}", catalog.string());
        auto const id = utils::register_string(name);
        PL_ASSERT(ids.insert(id).second, "Duplicate resource ID or ID hash collision: {}", name);
        auto resource_path = m_root / path(relative_path).lexically_normal();

        if (name.starts_with("texture."))
        {
            texture_paths.emplace(id, std::move(resource_path));
        }
        else if (name.starts_with("material."))
        {
            materials.push_back({.first = id, .second = std::move(resource_path)});
        }
        else if (name.starts_with("model."))
        {
            models.push_back({.first = id, .second = std::move(resource_path)});
        }
    }
    m_texture_paths = std::move(texture_paths);

    // Model descriptors supply sampler settings for their cataloged materials.
    std::unordered_map<resource_id, model::loaded_model::material_texture> material_textures;
    for (auto const& [id, model_path] : models)
    {
        auto& models_cache = rendering::model_cache::get();
        if (models_cache.get_model(id) != nullptr)
        {
            continue;
        }

        auto const name   = utils::get_string_from_id(id);
        auto       loaded = model::load_gltf(model_path, name);
        PL_ASSERT(loaded != nullptr, "Failed to load model '{}'.", name);
        for (auto const& [material_id, texture] : loaded->material_textures)
        {
            material_textures.insert_or_assign(material_id, texture);
        }
        for (auto const& [primitive_id, primitive] : loaded->primitives)
        {
            std::ignore = rendering::mesh_cache::get().add_mesh(primitive_id, primitive);
        }
        models_cache.add_model(id, std::move(loaded->model));
    }

    for (auto const& [id, material_path] : materials)
    {
        if (rendering::material_cache::get().get_material(id) != nullptr)
        {
            continue;
        }

        auto material = material::load_material(material_path);
        PL_ASSERT(material.has_value(), "Failed to load material '{}'.", material_path.string());
        rendering::sampler_details sampler{};
        if (auto const found = material_textures.find(id); found != material_textures.end())
        {
            sampler = found->second.sampler;
            if (material->base_color_texture == rendering::kDefaultTexture && found->second.image != 0)
            {
                material->base_color_texture = found->second.image;
            }
        }
        PL_ASSERT(load_material(id, *material, sampler) != 0, "Failed to load material '{}'.", material_path.string());
    }
}

auto resource_manager::load_material(resource_id t_id, rendering::material t_material, rendering::sampler_details const& t_sampler) -> resource_id
{
    auto& materials = rendering::material_cache::get();
    if (materials.get_material(t_id) != nullptr)
    {
        return t_id;
    }
    t_material.base_color_texture = load_texture_(t_material.base_color_texture, t_sampler);
    if (t_material.base_color_texture == 0)
    {
        return 0;
    }
    return materials.add_material(t_id, t_material);
}

auto resource_manager::load_texture_(resource_id t_id, rendering::sampler_details const& t_sampler) -> resource_id
{
    if (t_id == 0 || t_id == rendering::kDefaultTexture)
    {
        return rendering::kDefaultTexture;
    }

    auto& textures   = rendering::texture_cache::get();
    auto  texture_id = t_id;
    if (auto const* texture = textures.get_texture(t_id))
    {
        if (texture->details == t_sampler)
        {
            return t_id;
        }

        // A second sampler for the same image needs its own bindless descriptor.
        texture_id = utils::register_string(
            std::format(
                "texture-sampler.{}.{}.{}.{}.{}.{}", t_id, static_cast<int>(t_sampler.min_filter), static_cast<int>(t_sampler.mag_filter),
                static_cast<int>(t_sampler.mipmap), static_cast<int>(t_sampler.address_mode_u), static_cast<int>(t_sampler.address_mode_v)));
        if (textures.get_texture(texture_id) != nullptr)
        {
            return texture_id;
        }
    }

    auto const found = m_texture_paths.find(t_id);
    if (found == m_texture_paths.end())
    {
        LogError("Texture '{}' is missing from the resource catalog.", utils::get_string_from_id(t_id));
        return 0;
    }

    auto const image = image::load_image(found->second);
    if (image == nullptr)
    {
        return 0;
    }

    VkExtent2D const extent{
        .width  = static_cast<std::uint32_t>(image->width),
        .height = static_cast<std::uint32_t>(image->height),
    };
    return textures.add_texture(texture_id, extent, image->data, t_sampler) ? texture_id : 0;
}

auto resource_manager::load_image(resource_id t_id, std::filesystem::path const& t_path) -> std::shared_ptr<rendering::image_data>
{
    if (auto cached = m_images.get(t_id))
    {
        return cached;
    }

    auto loaded = image::load_image(t_path);
    return m_images.add(t_id, loaded) ? loaded : nullptr;
}

auto resource_manager::load_file(resource_id t_id, std::filesystem::path const& t_path) -> std::shared_ptr<fs::file>
{
    if (auto cached = m_files.get(t_id))
    {
        return cached;
    }

    auto contents = fs::read_file(t_path);
    if (!contents)
    {
        return nullptr;
    }

    auto loaded = std::make_shared<fs::file>(std::move(*contents));
    return m_files.add(t_id, loaded) ? loaded : nullptr;
}

auto resource_manager::get_image(resource_id const t_id) const -> std::shared_ptr<rendering::image_data>
{
    return m_images.get(t_id);
}

auto resource_manager::get_file(resource_id const t_id) const -> std::shared_ptr<fs::file>
{
    return m_files.get(t_id);
}

auto resource_manager::clear_cache() -> void
{
    m_texture_paths.clear();
    m_images.clear();
    m_files.clear();
}

}// namespace polos::resource
