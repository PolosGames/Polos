///
/// Copyright (c) 2026 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RESOURCE_RESOURCE_MANAGER_HPP
#define POLOS_RESOURCE_RESOURCE_MANAGER_HPP

#include "polos/polos_api.hpp"
#include "polos/resource/common.hpp"
#include "polos/resource/storage.hpp"

#include <filesystem>
#include <memory>
#include <unordered_map>

namespace polos::fs
{
struct file;
}// namespace polos::fs

namespace polos::rendering
{
struct image_data;
struct material;
struct sampler_details;
}// namespace polos::rendering

namespace polos::resource
{

/// Loads cataloged rendering resources into the rendering caches.
/// Catalog paths are relative to "Resources" beside the executable.
class POLOS_API resource_manager
{
public:
    resource_manager();
    ~resource_manager();
    /// Explicit resource root for tools and isolated tests.
    explicit resource_manager(std::filesystem::path t_resource_root);

    resource_manager(resource_manager&&)                         = delete;
    auto operator=(resource_manager&&) -> resource_manager&      = delete;
    resource_manager(resource_manager const&)                    = delete;
    auto operator=(resource_manager const&) -> resource_manager& = delete;

    [[nodiscard]] static auto get() -> resource_manager&;
    [[nodiscard]] auto        root() const -> std::filesystem::path const&;

    /// @brief Reads Resources/resources.yaml after the rendering caches are initialized.
    /// Loads models, materials and their referenced textures. Aborts if a required asset fails to load.
    auto load_catalog() -> void;

    /// @brief Registers a material and loads its texture from the catalog. Returns zero on failure.
    [[nodiscard]] auto load_material(resource_id t_id, rendering::material t_material, rendering::sampler_details const& t_sampler) -> resource_id;

    /// @brief Load and cache CPU data under tId, or return the cached data if already loaded.
    [[nodiscard]] auto load_image(resource_id t_id, std::filesystem::path const& t_path) -> std::shared_ptr<rendering::image_data>;
    [[nodiscard]] auto load_file(resource_id t_id, std::filesystem::path const& t_path) -> std::shared_ptr<fs::file>;

    [[nodiscard]] auto get_image(resource_id t_id) const -> std::shared_ptr<rendering::image_data>;
    [[nodiscard]] auto get_file(resource_id t_id) const -> std::shared_ptr<fs::file>;

    /// @brief Releases the manager's catalog paths and CPU data. The renderer owns its caches.
    auto clear_cache() -> void;
private:
    [[nodiscard]] auto load_texture_(resource_id t_id, rendering::sampler_details const& t_sampler) -> resource_id;

    std::filesystem::path                                  m_root;
    std::unordered_map<resource_id, std::filesystem::path> m_texture_paths;
    storage<rendering::image_data>                         m_images;
    storage<fs::file>                                      m_files;
};

}// namespace polos::resource

#endif// POLOS_RESOURCE_RESOURCE_MANAGER_HPP
