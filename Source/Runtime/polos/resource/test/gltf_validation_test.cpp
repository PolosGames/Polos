#include "polos/resource/gltf/gltf_loader.hpp"

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <limits>

namespace
{
class gltf_validation_test : public ::testing::Test
{
protected:
    std::filesystem::path m_directory;
    nlohmann::json        m_document;

    void SetUp() override
    {
        static std::atomic<unsigned> s_serial{};
        m_directory =
            std::filesystem::temp_directory_path() /
            ("polos-gltf-validation-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + "-" + std::to_string(s_serial++));
        std::filesystem::create_directories(m_directory / "Models");
        std::ofstream(m_directory / "Models/mesh.yaml") << "id: model.test\npath: mesh.gltf\nmaterials: []\n";
        m_document = {
            {"asset", {{"version", "2.0"}}},
            {"buffers", {{{"uri", "mesh.bin"}, {"byteLength", 36}}}},
            {"bufferViews", {{{"buffer", 0}, {"byteLength", 36}}}},
            {"accessors", {{{"bufferView", 0}, {"componentType", 5126}, {"type", "VEC3"}, {"count", 3}, {"min", {0, 0, 0}}, {"max", {0, 0, 0}}}}},
            {"meshes", {{{"name", "triangle"}, {"primitives", {{{"attributes", {{"POSITION", 0}}}}}}}}},
        };
    }

    void TearDown() override
    {
        std::filesystem::remove_all(m_directory);
    }

    auto load_() -> std::unique_ptr<polos::resource::model::loaded_model>
    {
        {
            std::array<char, 36> bytes{};
            std::ofstream        binary(m_directory / "mesh.bin", std::ios::binary);
            binary.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
            std::ofstream json(m_directory / "mesh.gltf");
            json << m_document.dump();
        }
        return polos::resource::model::load_gltf(m_directory / "Models/mesh.yaml");
    }
};

TEST_F(gltf_validation_test, AcceptsValidLoadedBuffer)
{
    ASSERT_NE(load_(), nullptr);
}

TEST_F(gltf_validation_test, RejectsInvalidReferences)
{
    m_document["accessors"][0]["bufferView"] = 100;
    EXPECT_EQ(load_(), nullptr);

    m_document["accessors"][0]["bufferView"] = 0;
    m_document["bufferViews"][0]["buffer"]   = -1;
    EXPECT_EQ(load_(), nullptr);

    m_document["bufferViews"][0]["buffer"] = 100;
    EXPECT_EQ(load_(), nullptr);

    m_document["bufferViews"][0]["buffer"]                            = 0;
    m_document["meshes"][0]["primitives"][0]["attributes"]["_UNUSED"] = 100;
    EXPECT_EQ(load_(), nullptr);
}

TEST_F(gltf_validation_test, RejectsInvalidByteRanges)
{
    m_document["bufferViews"][0]["byteLength"] = 37;
    EXPECT_EQ(load_(), nullptr);

    m_document["bufferViews"][0]["byteOffset"] = std::numeric_limits<std::uint64_t>::max() - 4095U;
    m_document["bufferViews"][0]["byteLength"] = 8192;
    EXPECT_EQ(load_(), nullptr);

    m_document["bufferViews"][0]["byteOffset"] = 0;
    m_document["bufferViews"][0]["byteLength"] = 36;
    m_document["accessors"][0]["byteOffset"]   = 40;
    EXPECT_EQ(load_(), nullptr);

    m_document["accessors"][0]["byteOffset"] = 4;
    EXPECT_EQ(load_(), nullptr);

    m_document["accessors"][0]["byteOffset"] = 0;
    m_document["accessors"][0]["count"]      = std::numeric_limits<std::uint64_t>::max();
    EXPECT_EQ(load_(), nullptr);

    m_document["accessors"][0]["count"]        = 3;
    m_document["bufferViews"][0]["byteStride"] = 8;
    EXPECT_EQ(load_(), nullptr);
}

TEST_F(gltf_validation_test, RejectsSpecViolationsInStrictMode)
{
    m_document["accessors"][0]["count"] = 0;
    EXPECT_EQ(load_(), nullptr);

    m_document["accessors"][0]["count"]      = 3;
    m_document["accessors"][0]["normalized"] = true;
    EXPECT_EQ(load_(), nullptr);

    m_document["accessors"][0]["normalized"]   = false;
    m_document["bufferViews"][0]["byteStride"] = 14;
    EXPECT_EQ(load_(), nullptr);
}

TEST_F(gltf_validation_test, RejectsMissingBufferData)
{
    m_document["buffers"][0].erase("uri");
    EXPECT_EQ(load_(), nullptr);
}

TEST_F(gltf_validation_test, RejectsAccessorWithoutBufferView)
{
    m_document["accessors"][0].erase("bufferView");
    EXPECT_EQ(load_(), nullptr);
}

TEST_F(gltf_validation_test, RejectsUnsupportedSparseAccessor)
{
    m_document["accessors"][0]["sparse"] = {{"count", 1}, {"indices", {{"bufferView", 0}, {"componentType", 5121}}}, {"values", {{"bufferView", 0}}}};
    EXPECT_EQ(load_(), nullptr);
}
}// namespace
