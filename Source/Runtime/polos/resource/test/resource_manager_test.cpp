#include "polos/filesystem/file.hpp"
#include "polos/rendering/cache/material_cache.hpp"
#include "polos/rendering/cache/model_cache.hpp"
#include "polos/rendering/resources/image_data.hpp"
#include "polos/resource/resource_manager.hpp"

#include <gtest/gtest.h>

#include <array>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <type_traits>
#include <vector>

namespace
{
using polos::resource::resource_manager;
static_assert(std::is_same_v<decltype(std::declval<resource_manager&>().load_catalog()), void>);

// Accessors accept ResourceId only; strings and filesystem paths cannot select resources.
static_assert(!std::is_invocable_v<decltype(&resource_manager::get_image), resource_manager const&, char const*>);
static_assert(!std::is_invocable_v<decltype(&polos::rendering::model_cache::get_model), polos::rendering::model_cache const&, std::string_view>);
static_assert(!std::is_invocable_v<decltype(&resource_manager::get_file), resource_manager const&, std::filesystem::path>);

class resource_manager_test : public ::testing::Test
{
protected:
    std::filesystem::path             m_directory;
    std::unique_ptr<resource_manager> m_resources;
    polos::rendering::model_cache     m_models;
    polos::rendering::material_cache  m_materials;

    void SetUp() override
    {
        ::testing::FLAGS_gtest_death_test_style = "threadsafe";
        static std::atomic<unsigned> s_serial{};
        m_directory = std::filesystem::temp_directory_path() /
                      ("polos-resources-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + "-" + std::to_string(s_serial++));
        std::filesystem::create_directories(m_directory / "Resources");
        m_resources = std::make_unique<resource_manager>(m_directory / "Resources");
        ASSERT_TRUE(m_models.create({}));
        ASSERT_TRUE(m_materials.create({}));
    }

    void TearDown() override
    {
        m_resources.reset();
        std::filesystem::remove_all(m_directory);
    }

    auto write_(std::string_view t_path, std::string_view t_text) -> void
    {
        auto target = m_directory / "Resources" / t_path;
        std::filesystem::create_directories(target.parent_path());
        std::ofstream file(target);
        file << t_text;
    }

    auto catalog_(std::initializer_list<std::pair<std::string_view, std::string_view>> t_entries) -> void
    {
        if (t_entries.size() == 0U)
        {
            write_("resources.yaml", "resources: []\n");
        }
        else
        {
            std::string catalog = "resources:\n";
            for (auto const& [id, path] : t_entries)
            {
                catalog += "  - id: " + std::string(id) + "\n    path: " + std::string(path) + "\n";
            }
            write_("resources.yaml", catalog);
        }
        m_resources->load_catalog();
    }

    auto write_model_(std::string_view t_path) -> void
    {
        write_(t_path, "id: model.test\npath: test.gltf\nmaterials: []\n");
        write_("test.gltf", R"({"asset":{"version":"2.0"},"nodes":[{"name":"Root"}]})");
    }

    auto write_image_(std::string_view t_path, unsigned char t_red) -> void
    {
        // One uncompressed RGBA pixel, top-left origin, BGRA byte order.
        std::array<unsigned char, 18> header{};
        header[2]  = 2;
        header[12] = 1;
        header[14] = 1;
        header[16] = 32;
        header[17] = 0x28;
        std::array<unsigned char, 4> const pixel{0x33, 0x22, t_red, 0xFF};

        auto target = m_directory / "Resources" / t_path;
        std::filesystem::create_directories(target.parent_path());
        std::ofstream file(target, std::ios::binary);
        file.write(reinterpret_cast<char const*>(header.data()), static_cast<std::streamsize>(header.size()));
        file.write(reinterpret_cast<char const*>(pixel.data()), static_cast<std::streamsize>(pixel.size()));
    }
};

TEST_F(resource_manager_test, GettersReturnNullBeforeCatalogLoad)
{
    write_image_("pixel.tga", 0x11);

    EXPECT_EQ(m_resources->get_image("pixel"_sid), nullptr);
    EXPECT_EQ(m_models.get_model("model.test"_sid), nullptr);
}

TEST_F(resource_manager_test, LoadsImagesFromExplicitPathsWithoutCatalog)
{
    write_image_("pixel.tga", 0x11);
    auto const path = m_directory / "pixel.tga";
    std::filesystem::rename(m_directory / "Resources/pixel.tga", path);

    auto image = m_resources->load_image("dynamic.image"_sid, path);

    ASSERT_NE(image, nullptr);
    EXPECT_EQ(image->width, 1);
    EXPECT_EQ(image->height, 1);
    EXPECT_EQ(image->components, 4);
    ASSERT_EQ(image->data.size(), 4U);
    EXPECT_EQ(image->data[0], 0x11);
    std::filesystem::remove(path);
    EXPECT_EQ(m_resources->get_image("dynamic.image"_sid), image);
}

TEST_F(resource_manager_test, LoadsBinaryFilesFromPathsWithoutCatalog)
{
    write_("data.bin", std::string_view("a\0b", 3));
    auto const path = m_directory / "Resources/data.bin";

    auto file = m_resources->load_file("dynamic.file"_sid, path);

    ASSERT_NE(file, nullptr);
    EXPECT_EQ(m_resources->get_file("dynamic.file"_sid), file);
    EXPECT_EQ(file->size, 3U);
    EXPECT_EQ(file->uncompressed_size, 3U);
    EXPECT_EQ(file->path, path);
    EXPECT_EQ(file->stem_name, "data");
    EXPECT_EQ(file->custom_name, "data.bin");
    EXPECT_EQ(file->data, (std::vector<std::byte>{std::byte{0x61}, std::byte{0}, std::byte{0x62}}));
}

TEST_F(resource_manager_test, LoadsEmptyFilesFromPaths)
{
    write_("empty.bin", "");
    auto file = m_resources->load_file("empty.path"_sid, m_directory / "Resources/empty.bin");

    ASSERT_NE(file, nullptr);
    EXPECT_TRUE(file->data.empty());
    EXPECT_EQ(file->size, 0U);
    EXPECT_EQ(file->uncompressed_size, 0U);
}

TEST_F(resource_manager_test, FailedExplicitLoadsLeaveIdsAvailableForRetry)
{
    auto const missing = m_directory / "Resources/pixel.tga";

    EXPECT_EQ(m_resources->load_image("retry.image"_sid, missing), nullptr);
    EXPECT_EQ(m_resources->get_image("retry.image"_sid), nullptr);
    EXPECT_EQ(m_resources->load_file("retry.file"_sid, missing), nullptr);
    EXPECT_EQ(m_resources->get_file("retry.file"_sid), nullptr);

    write_image_("pixel.tga", 0x55);
    auto image = m_resources->load_image("retry.image"_sid, missing);
    ASSERT_NE(image, nullptr);
    EXPECT_EQ(image->data[0], 0x55);
    EXPECT_NE(m_resources->load_file("retry.file"_sid, missing), nullptr);
}

TEST_F(resource_manager_test, ExplicitLoadsCanCacheBothRepresentationsUnderOneId)
{
    write_image_("pixel.tga", 0x11);
    auto const path = m_directory / "Resources/pixel.tga";

    auto image = m_resources->load_image("pixel"_sid, path);
    auto file  = m_resources->load_file("pixel"_sid, path);

    ASSERT_NE(image, nullptr);
    ASSERT_NE(file, nullptr);
    EXPECT_EQ(m_resources->get_image("pixel"_sid), image);
    EXPECT_EQ(m_resources->get_file("pixel"_sid), file);
    EXPECT_EQ(image->data.size(), 4U);
    EXPECT_EQ(file->size, 22U);
}

TEST_F(resource_manager_test, CatalogPreloadsModelsAndMaterialsIntoTheirCaches)
{
    write_model_("Models/test.yaml");
    write_("Materials/test.yaml", "baseColorFactor: [0.1, 0.2, 0.3, 1.0]\ntilingFactor: 2.5\n");
    write_("Materials/untiled.yaml", "id: material.untiled\n");
    catalog_({{"model.test", "Models/test.yaml"}, {"material.test", "Materials/test.yaml"}, {"material.untiled", "Materials/untiled.yaml"}});

    std::filesystem::remove_all(m_directory / "Resources");
    auto const* model = m_models.get_model("model.test"_sid);
    ASSERT_NE(model, nullptr);
    ASSERT_EQ(model->nodes.size(), 1U);
    EXPECT_EQ(model->nodes[0].name, "Root");
    EXPECT_EQ(model->root_nodes, (std::vector<std::size_t>{0U}));

    auto const* material = m_materials.get_material("material.test"_sid);
    ASSERT_NE(material, nullptr);
    EXPECT_EQ(material->base_color_factor, glm::vec4(0.1F, 0.2F, 0.3F, 1.0F));
    EXPECT_EQ(material->base_color_texture, polos::rendering::kDefaultTexture);
    EXPECT_FLOAT_EQ(material->tiling_factor, 2.5F);

    auto const* untiled = m_materials.get_material("material.untiled"_sid);
    ASSERT_NE(untiled, nullptr);
    EXPECT_FLOAT_EQ(untiled->tiling_factor, 1.0F);
}

TEST_F(resource_manager_test, RegistersTexturePathsWithoutDecodingUnreferencedImages)
{
    catalog_({{"texture.unused", "missing.png"}});
    EXPECT_EQ(m_resources->get_image("texture.unused"_sid), nullptr);
}

TEST_F(resource_manager_test, InvalidOrDuplicateIdsAbort)
{
    EXPECT_DEATH(catalog_({{"texture.one", "a.png"}, {"texture.one", "b.png"}}), "");
    EXPECT_DEATH(catalog_({{"", "a.png"}}), "");
}

TEST_F(resource_manager_test, SharedReferencesSurviveCacheClearing)
{
    write_image_("pixel.tga", 0x77);
    write_("data.bin", "data");
    auto const image = m_resources->load_image("pixel"_sid, m_directory / "Resources/pixel.tga");
    auto const file  = m_resources->load_file("data"_sid, m_directory / "Resources/data.bin");

    ASSERT_NE(image, nullptr);
    ASSERT_NE(file, nullptr);
    m_resources->clear_cache();

    EXPECT_EQ(m_resources->get_image("pixel"_sid), nullptr);
    EXPECT_EQ(m_resources->get_file("data"_sid), nullptr);
    EXPECT_EQ(image->data[0], 0x77);
    EXPECT_EQ(file->data.size(), 4U);
}

TEST_F(resource_manager_test, CatalogPreservesModelIdentityAcrossDescriptorMoves)
{
    write_model_("Models/moved.yaml");
    catalog_({{"model.Sponza", "Models/moved.yaml"}});

    EXPECT_NE(m_models.get_model("model.Sponza"_sid), nullptr);
    EXPECT_EQ(m_models.get_model("model.test"_sid), nullptr);
}

TEST_F(resource_manager_test, MissingOrMalformedCatalogAborts)
{
    EXPECT_DEATH(m_resources->load_catalog(), "");
    for (auto catalog : {"{broken", "{}", "resources: {}\n", "resources:\n  - id: texture.test\n"})
    {
        SCOPED_TRACE(catalog);
        write_("resources.yaml", catalog);
        EXPECT_DEATH(m_resources->load_catalog(), "");
    }
}

TEST_F(resource_manager_test, MissingModelOrMaterialAbortsCatalogLoading)
{
    EXPECT_DEATH(catalog_({{"model.test", "Models/missing.yaml"}}), "");
    EXPECT_DEATH(catalog_({{"material.test", "Materials/missing.yaml"}}), "");
}

TEST_F(resource_manager_test, UnavailableResourceRootAbortsCatalogLoading)
{
    resource_manager unavailable(std::filesystem::path{});

    EXPECT_DEATH(unavailable.load_catalog(), "");
}

TEST(resource_managerRootTest, DefaultRootIsResourcesBesideExecutable)
{
    resource_manager resources;
#ifdef __linux__
    EXPECT_EQ(resources.root(), std::filesystem::read_symlink("/proc/self/exe").parent_path() / "Resources");
#endif
    EXPECT_EQ(resources.root().filename(), "Resources");
}
}// namespace
