#include "polos/rendering/common.hpp"
#include "polos/resource/gltf/gltf_loader.hpp"

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include <array>
#include <atomic>
#include <bit>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <future>
#include <limits>

namespace
{
using json         = nlohmann::json;
namespace resource = polos::resource::model;

class gltf_loader_test : public ::testing::Test
{
protected:
    std::filesystem::path     m_directory;
    std::vector<std::uint8_t> m_bytes;
    json                      m_document;

    void SetUp() override
    {
        static std::atomic<unsigned> s_serial{};
        m_directory = std::filesystem::temp_directory_path() /
                      ("polos-gltf-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + "-" + std::to_string(s_serial++));
        std::filesystem::create_directories(m_directory / "Models");
        m_document = {
            {"asset", {{"version", "2.0"}}}, {"buffers", json::array()}, {"bufferViews", json::array()}, {"accessors", json::array()},
            {"meshes", json::array({{{"primitives", json::array({{{"attributes", json::object()}}})}}})}
        };
        auto view                                = add_view_(floats_({0, 0, 0, 1, 0, 0, 0, 1, 0}));
        auto position                            = add_accessor_(view, "VEC3", 3, 5126);
        m_document["accessors"][position]["min"] = {0, 0, 0};
        m_document["accessors"][position]["max"] = {1, 1, 0};
        primitive_()["attributes"]["POSITION"]   = position;
    }

    void TearDown() override
    {
        std::filesystem::remove_all(m_directory);
    }

    auto primitive_() -> json&
    {
        return m_document["meshes"][0]["primitives"][0];
    }

    static void append_unsigned_(std::vector<std::uint8_t>& t_output, std::uint32_t t_value, unsigned t_width)
    {
        for (unsigned i = 0; i < t_width; ++i)
        {
            t_output.push_back(static_cast<std::uint8_t>(t_value >> (i * 8U)));
        }
    }

    static std::vector<std::uint8_t> floats_(std::initializer_list<float> t_values)
    {
        std::vector<std::uint8_t> result;
        for (float value : t_values)
        {
            append_unsigned_(result, std::bit_cast<std::uint32_t>(value), 4);
        }
        return result;
    }

    auto add_view_(std::vector<std::uint8_t> const& t_data, unsigned t_stride = 0) -> std::size_t
    {
        while (m_bytes.size() % 4 != 0)
        {
            m_bytes.push_back(0);
        }
        auto index = m_document["bufferViews"].size();
        json view  = {{"buffer", 0}, {"byteOffset", m_bytes.size()}, {"byteLength", t_data.size()}};
        if (t_stride != 0)
        {
            view["byteStride"] = t_stride;
        }
        m_document["bufferViews"].push_back(view);
        m_bytes.insert(m_bytes.end(), t_data.begin(), t_data.end());
        return index;
    }

    auto add_accessor_(std::size_t t_view, std::string const& t_type, unsigned t_count, int t_component, bool t_normalized = false, unsigned t_offset = 0)
        -> std::size_t
    {
        auto index = m_document["accessors"].size();
        m_document["accessors"].push_back(
            {{"bufferView", t_view}, {"byteOffset", t_offset}, {"type", t_type}, {"componentType", t_component}, {"count", t_count},
                {"normalized", t_normalized}});
        return index;
    }

    auto write_(std::string_view t_material_id = {}) -> std::filesystem::path
    {
        m_document["buffers"] = json::array({{{"uri", "mesh.bin"}, {"byteLength", m_bytes.size()}}});
        std::ofstream binary(m_directory / "mesh.bin", std::ios::binary);
        binary.write(reinterpret_cast<char const*>(m_bytes.data()), static_cast<std::streamsize>(m_bytes.size()));
        std::ofstream json(m_directory / "mesh.gltf");
        json << m_document.dump();
        auto const    descriptor_path = m_directory / "Models/mesh.yaml";
        std::ofstream descriptor(descriptor_path);
        descriptor << "id: model.test\npath: mesh.gltf\n";
        if (!t_material_id.empty())
        {
            descriptor << "materials:\n  - id: " << t_material_id << '\n';
        }
        return descriptor_path;
    }
};

TEST_F(gltf_loader_test, LoadsPackedPositionsAndDefaultsWithoutIndices)
{
    auto result = resource::load_gltf(write_());

    ASSERT_TRUE(result);

    auto const& model = result->model;

    ASSERT_EQ(model.meshes.size(), 1U);
    ASSERT_EQ(model.meshes[0].primitives.size(), 1U);
    ASSERT_EQ(result->primitives.size(), 1U);
    auto const& [id, part] = result->primitives[0];
    EXPECT_EQ(model.meshes[0].primitives[0], id);
    EXPECT_EQ(id, "model.test.mesh.0.0"_sid);
    EXPECT_EQ(part.primitive_indices, (std::vector<std::uint32_t>{0, 1, 2}));
    EXPECT_EQ(part.material, polos::rendering::kDefaultMaterial);
    auto const& vertices = part.primitive_vertices;

    ASSERT_EQ(vertices.size(), 3U);
    EXPECT_FLOAT_EQ(vertices[1].position.x, 1);
    EXPECT_FLOAT_EQ(vertices[2].position.y, 1);
    EXPECT_EQ(vertices[0].color, glm::vec4(1));
    EXPECT_EQ(vertices[0].tex_coord, glm::vec2(0));
    EXPECT_FLOAT_EQ(vertices[0].tangent.w, 1);
}

TEST_F(gltf_loader_test, LoadsSeparatePositionsAndInterleavedNormalsAndUvsWithOffsets)
{
    auto view                                = add_view_(floats_({0, 0, 1, 0, 0, 0, 1, 0, 1, 0, 1, 0, 0, 0, 1}), 20);
    primitive_()["attributes"]["NORMAL"]     = add_accessor_(view, "VEC3", 3, 5126);
    primitive_()["attributes"]["TEXCOORD_0"] = add_accessor_(view, "VEC2", 3, 5126, false, 12);
    auto tangent_view                        = add_view_(floats_({1, 0, 0, 1, 0, 1, 0, -1, 0, 0, 1, 1}));
    primitive_()["attributes"]["TANGENT"]    = add_accessor_(tangent_view, "VEC4", 3, 5126);

    auto result = resource::load_gltf(write_());

    ASSERT_TRUE(result);

    ASSERT_EQ(result->model.meshes.size(), 1U);
    ASSERT_EQ(result->model.meshes[0].primitives.size(), 1U);
    auto const& vertices = result->primitives[0].second.primitive_vertices;
    ASSERT_EQ(vertices.size(), 3U);

    EXPECT_EQ(vertices[0].normal, glm::vec3(0, 0, 1));
    EXPECT_EQ(vertices[1].normal, glm::vec3(0, 1, 0));
    EXPECT_EQ(vertices[2].normal, glm::vec3(1, 0, 0));
    EXPECT_EQ(vertices[1].tex_coord, glm::vec2(1, 1));
    EXPECT_EQ(vertices[2].tex_coord, glm::vec2(0, 0));
    EXPECT_EQ(vertices[1].tangent, glm::vec4(0, 1, 0, -1));
    EXPECT_FLOAT_EQ(vertices[2].position.y, 1);
}

TEST_F(gltf_loader_test, DecodesNormalizedByteRgbBeforePositionAndKeepsAlphaOne)
{
    // RGB byte vertices require a four-byte stride, including padding.
    auto view                             = add_view_({255, 128, 0, 0, 0, 255, 64, 0, 128, 0, 255, 0}, 4);
    primitive_()["attributes"]["COLOR_0"] = add_accessor_(view, "VEC3", 3, 5121, true);

    auto result = resource::load_gltf(write_());

    ASSERT_TRUE(result);

    ASSERT_EQ(result->model.meshes.size(), 1U);
    ASSERT_EQ(result->model.meshes[0].primitives.size(), 1U);
    auto const& vertices = result->primitives[0].second.primitive_vertices;
    ASSERT_EQ(vertices.size(), 3U);

    EXPECT_FLOAT_EQ(vertices[0].color.r, 1);
    EXPECT_FLOAT_EQ(vertices[0].color.g, 128.0F / 255.0F);
    EXPECT_FLOAT_EQ(vertices[0].color.b, 0);
    EXPECT_FLOAT_EQ(vertices[0].color.a, 1);
    EXPECT_FLOAT_EQ(vertices[1].color.b, 64.0F / 255.0F);
    EXPECT_FLOAT_EQ(vertices[2].position.y, 1);
}

TEST_F(gltf_loader_test, DecodesNormalizedShortRgbaAndUvs)
{
    std::vector<std::uint8_t> data;
    for (auto value : {65535U, 32768U, 0U, 16384U, 0U, 65535U, 32768U, 65535U, 16384U, 0U, 65535U, 0U})
    {
        append_unsigned_(data, value, 2);
    }
    auto view                             = add_view_(data);
    primitive_()["attributes"]["COLOR_0"] = add_accessor_(view, "VEC4", 3, 5123, true);
    data.clear();
    for (auto value : {0U, 65535U, 32768U, 16384U, 65535U, 0U})
    {
        append_unsigned_(data, value, 2);
    }
    view                                     = add_view_(data);
    primitive_()["attributes"]["TEXCOORD_0"] = add_accessor_(view, "VEC2", 3, 5123, true);

    auto result = resource::load_gltf(write_());

    ASSERT_TRUE(result);

    ASSERT_EQ(result->model.meshes.size(), 1U);
    ASSERT_EQ(result->model.meshes[0].primitives.size(), 1U);
    auto const& vertices = result->primitives[0].second.primitive_vertices;
    ASSERT_EQ(vertices.size(), 3U);

    EXPECT_FLOAT_EQ(vertices[0].color.g, 32768.0F / 65535.0F);
    EXPECT_FLOAT_EQ(vertices[0].color.a, 16384.0F / 65535.0F);
    EXPECT_FLOAT_EQ(vertices[2].color.a, 0);
    EXPECT_EQ(vertices[0].tex_coord, glm::vec2(0, 0));
    EXPECT_FLOAT_EQ(vertices[1].tex_coord.x, 32768.0F / 65535.0F);
    EXPECT_FLOAT_EQ(vertices[1].tex_coord.y, 1.0F - 16384.0F / 65535.0F);
}

TEST_F(gltf_loader_test, LoadsAllUnsignedIndexWidths)
{
    struct index_format
    {
        unsigned width;
        int      component_type;
    };

    constexpr std::array kFormats{
        index_format{1U, 5121},
        index_format{2U, 5123},
        index_format{4U, 5125},
    };

    std::vector<std::uint32_t> const expected{0, 2, 1, 1, 2, 0};
    for (auto const [width, component_type] : kFormats)
    {
        SCOPED_TRACE(width);

        std::vector<std::uint8_t> data(4, 255);
        for (auto index : expected)
        {
            append_unsigned_(data, index, width);
        }
        auto view               = add_view_(data);
        primitive_()["indices"] = add_accessor_(view, "SCALAR", 6, component_type, false, 4);

        auto result = resource::load_gltf(write_());
        ASSERT_TRUE(result);
        ASSERT_EQ(result->model.meshes.size(), 1U);
        ASSERT_EQ(result->model.meshes[0].primitives.size(), 1U);
        auto const& part = result->primitives[0].second;
        EXPECT_EQ(part.primitive_indices, expected);
        EXPECT_EQ(part.primitive_vertices.size(), 3U);
    }
}

TEST_F(gltf_loader_test, KeepsIndexedQuadVerticesInAccessorOrder)
{
    auto view                                = add_view_(floats_({0, 0, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0}));
    auto position                            = add_accessor_(view, "VEC3", 4, 5126);
    m_document["accessors"][position]["min"] = {0, 0, 0};
    m_document["accessors"][position]["max"] = {1, 1, 0};
    primitive_()["attributes"]["POSITION"]   = position;
    view                                     = add_view_(floats_({0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1}));
    primitive_()["attributes"]["NORMAL"]     = add_accessor_(view, "VEC3", 4, 5126);
    view                                     = add_view_(floats_({0, 0, 1, 0, 1, 1, 0, 1}));
    primitive_()["attributes"]["TEXCOORD_0"] = add_accessor_(view, "VEC2", 4, 5126);
    view                                     = add_view_({255, 0, 0, 0, 0, 255, 0, 0, 0, 0, 255, 0, 255, 255, 255, 0}, 4);
    primitive_()["attributes"]["COLOR_0"]    = add_accessor_(view, "VEC3", 4, 5121, true);
    std::vector<std::uint8_t> indices;
    for (auto index : {0U, 2U, 1U, 0U, 3U, 2U})
    {
        append_unsigned_(indices, index, 2);
    }
    view                    = add_view_(indices);
    primitive_()["indices"] = add_accessor_(view, "SCALAR", 6, 5123);

    auto result = resource::load_gltf(write_());
    ASSERT_TRUE(result);
    auto const& part     = result->primitives[0].second;
    auto const& vertices = part.primitive_vertices;
    EXPECT_EQ(part.primitive_indices, (std::vector<std::uint32_t>{0, 2, 1, 0, 3, 2}));
    ASSERT_EQ(vertices.size(), 4U);
    std::array const expected_uvs{glm::vec2(0, 0), glm::vec2(1, 0), glm::vec2(1, 1), glm::vec2(0, 1)};
    std::array const expected_colors{glm::vec4(1, 0, 0, 1), glm::vec4(0, 1, 0, 1), glm::vec4(0, 0, 1, 1), glm::vec4(1, 1, 1, 1)};
    for (std::size_t i{0}; i < vertices.size(); ++i)
    {
        EXPECT_EQ(vertices[i].position, glm::vec3(expected_uvs[i], 0));
        EXPECT_EQ(vertices[i].tex_coord, glm::vec2(expected_uvs[i].x, 1.0F - expected_uvs[i].y));
        EXPECT_EQ(vertices[i].color, expected_colors[i]);
        EXPECT_EQ(vertices[i].normal, glm::vec3(0, 0, 1));
        EXPECT_FLOAT_EQ(vertices[i].tangent.w, 1);
    }
}

TEST_F(gltf_loader_test, DecodesNormalizedByteUvsAndFloatRgb)
{
    auto view                                = add_view_({0, 255, 0, 0, 128, 0, 0, 0, 255, 128, 0, 0}, 4);
    primitive_()["attributes"]["TEXCOORD_0"] = add_accessor_(view, "VEC2", 3, 5121, true);
    view                                     = add_view_(floats_({1, 0.5F, 0, 0, 1, 0.25F, 0.25F, 0, 1}));
    primitive_()["attributes"]["COLOR_0"]    = add_accessor_(view, "VEC3", 3, 5126);

    auto result = resource::load_gltf(write_());
    ASSERT_TRUE(result);
    auto const& vertices = result->primitives[0].second.primitive_vertices;
    ASSERT_EQ(vertices.size(), 3U);
    EXPECT_EQ(vertices[0].tex_coord, glm::vec2(0, 0));
    EXPECT_FLOAT_EQ(vertices[1].tex_coord.x, 128.0F / 255.0F);
    EXPECT_EQ(vertices[0].color, glm::vec4(1, 0.5F, 0, 1));
    EXPECT_EQ(vertices[1].color, glm::vec4(0, 1, 0.25F, 1));
}

TEST_F(gltf_loader_test, LoadsMultipleMeshesAndMaterialsWithoutTextures)
{
    m_document["meshes"][0]["name"] = "Sword";
    m_document["materials"]         = json::array(
        {{{"alphaMode", "MASK"}, {"alphaCutoff", 0.25}, {"emissiveFactor", {0.1, 0.2, 0.3}},
            {"pbrMetallicRoughness", {{"baseColorFactor", {0.2, 0.3, 0.4, 0.5}}, {"metallicFactor", 0.25}, {"roughnessFactor", 0.75}}}}});
    auto primitive        = primitive_();
    primitive["material"] = 0;
    m_document["meshes"][0]["primitives"].push_back(primitive);
    m_document["meshes"].push_back({{"name", "second"}, {"primitives", json::array({primitive})}});

    auto result = resource::load_gltf(write_("material.Sword"));
    ASSERT_TRUE(result);
    ASSERT_EQ(result->model.meshes.size(), 2U);
    ASSERT_EQ(result->model.meshes[0].primitives.size(), 2U);
    ASSERT_EQ(result->model.meshes[1].primitives.size(), 1U);
    ASSERT_EQ(result->primitives.size(), 3U);
    EXPECT_EQ(result->model.meshes[0].primitives[0], result->primitives[0].first);
    EXPECT_EQ(result->model.meshes[0].primitives[1], result->primitives[1].first);
    EXPECT_EQ(result->model.meshes[1].primitives[0], result->primitives[2].first);
    EXPECT_EQ(result->model.meshes[1].name, "mesh.second");
    EXPECT_EQ(result->primitives[0].second.material, polos::rendering::kDefaultMaterial);
    EXPECT_EQ(result->primitives[1].second.material, "material.Sword"_sid);
    EXPECT_EQ(result->primitives[2].second.material, "material.Sword"_sid);
    EXPECT_EQ(result->primitives[2].second.primitive_vertices.size(), 3U);
    EXPECT_TRUE(result->material_textures.empty());
}

TEST_F(gltf_loader_test, RejectsMismatchedAttributeCountsInEitherDirection)
{
    for (auto count : {2U, 4U})
    {
        SCOPED_TRACE(count);
        auto view                            = add_view_(std::vector<std::uint8_t>(count * 12U));
        primitive_()["attributes"]["NORMAL"] = add_accessor_(view, "VEC3", count, 5126);
        EXPECT_FALSE(resource::load_gltf(write_()));
    }
}

TEST_F(gltf_loader_test, RejectsAttributesWiderThanTheVertexLayout)
{
    auto view                                = add_view_(floats_({0, 0, 1, 0, 1, 0, 1, 0, 0}));
    primitive_()["attributes"]["TEXCOORD_0"] = add_accessor_(view, "VEC3", 3, 5126);
    EXPECT_FALSE(resource::load_gltf(write_()));
}

TEST_F(gltf_loader_test, RejectsMissingPositionsAndUnsupportedModes)
{
    auto const original        = m_document;
    primitive_()["attributes"] = {{"NORMAL", 0}};
    EXPECT_FALSE(resource::load_gltf(write_()));
    for (auto mode : {0, 1, 5, 6})
    {
        m_document           = original;
        primitive_()["mode"] = mode;
        EXPECT_FALSE(resource::load_gltf(write_()));
    }
}

TEST_F(gltf_loader_test, RecordsExternalTextureIdsAndRejectsInvalidMaterials)
{
    m_document["images"]                     = json::array({{{"uri", "textures/missing.png"}}});
    m_document["textures"]                   = json::array({{{"source", 0}}});
    m_document["materials"]                  = json::array({{{"pbrMetallicRoughness", {{"baseColorTexture", {{"index", 0}}}}}}});
    primitive_()["material"]                 = 0;
    auto view                                = add_view_(floats_({0, 0, 1, 0, 0, 1}));
    primitive_()["attributes"]["TEXCOORD_0"] = add_accessor_(view, "VEC2", 3, 5126);

    auto result = resource::load_gltf(write_("material.test"));
    ASSERT_TRUE(result);
    ASSERT_TRUE(result->material_textures.contains("material.test"_sid));
    EXPECT_EQ(result->material_textures.at("material.test"_sid).image, "texture.missing"_sid);

    m_document["materials"] = json::array({{{"alphaMode", "INVALID"}}});
    EXPECT_FALSE(resource::load_gltf(write_("material.test")));
}

TEST_F(gltf_loader_test, ResolvesRelativeImagesAndSharedSamplerIndices)
{
    std::string const filename               = "sampler.png";
    m_document["images"]                     = json::array({{{"uri", "textures/" + filename}}});
    m_document["samplers"]                   = json::array({{{"minFilter", 9986}, {"magFilter", 9729}, {"wrapS", 33071}, {"wrapT", 33648}}});
    m_document["textures"]                   = json::array({{{"source", 0}, {"sampler", 0}}, {{"source", 0}, {"sampler", 0}}});
    m_document["materials"]                  = json::array({{{"pbrMetallicRoughness", {{"baseColorTexture", {{"index", 1}}}}}}});
    primitive_()["material"]                 = 0;
    auto view                                = add_view_(floats_({0, 0, 1, 0, 0, 1}));
    primitive_()["attributes"]["TEXCOORD_0"] = add_accessor_(view, "VEC2", 3, 5126);

    auto result = resource::load_gltf(write_("material.test"));
    ASSERT_TRUE(result);
    ASSERT_TRUE(result->material_textures.contains("material.test"_sid));
    auto const& texture = result->material_textures.at("material.test"_sid);
    EXPECT_EQ(texture.image, "texture.sampler"_sid);
    EXPECT_EQ(texture.sampler.min_filter, VK_FILTER_NEAREST);
    EXPECT_EQ(texture.sampler.mag_filter, VK_FILTER_LINEAR);
    EXPECT_EQ(texture.sampler.mipmap, VK_SAMPLER_MIPMAP_MODE_LINEAR);
    EXPECT_EQ(texture.sampler.address_mode_u, VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE);
    EXPECT_EQ(texture.sampler.address_mode_v, VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT);
}

TEST_F(gltf_loader_test, RejectsMalformedAccessorsAndRanges)
{
    auto const original                 = m_document;
    auto       expect_rejected_document = [&](auto t_mutate) {
        m_document = original;
        t_mutate();
        EXPECT_FALSE(resource::load_gltf(write_())) << m_document.dump();
    };

    expect_rejected_document([&] {
        primitive_()["attributes"]["POSITION"] = -1;
    });

    expect_rejected_document([&] {
        primitive_()["attributes"]["POSITION"] = 100;
    });

    expect_rejected_document([&] {
        primitive_()["attributes"].erase("POSITION");
    });

    expect_rejected_document([&] {
        m_document["accessors"][0].erase("bufferView");
    });

    expect_rejected_document([&] {
        m_document["accessors"][0]["bufferView"] = 100;
    });

    expect_rejected_document([&] {
        m_document["bufferViews"][0]["buffer"] = 100;
    });

    expect_rejected_document([&] {
        m_document["bufferViews"][0]["byteLength"] = m_bytes.size() + 1;
    });

    expect_rejected_document([&] {
        m_document["accessors"][0]["byteOffset"] = 40;
    });

    expect_rejected_document([&] {
        m_document["accessors"][0]["byteOffset"] = 4;
    });

    expect_rejected_document([&] {
        m_document["accessors"][0]["count"] = std::numeric_limits<std::uint64_t>::max();
    });

    expect_rejected_document([&] {
        m_document["accessors"][0]["type"] = "MAT4";
    });

    expect_rejected_document([&] {
        m_document["accessors"][0]["componentType"] = 9999;
    });

    expect_rejected_document([&] {
        m_document["accessors"][0]["normalized"] = true;
    });

    expect_rejected_document([&] {
        m_document["accessors"][0]["sparse"] = {{"count", 1}, {"indices", {{"bufferView", 0}, {"componentType", 5121}}}, {"values", {{"bufferView", 0}}}};
    });

    expect_rejected_document([&] {
        auto accessor     = m_document["accessors"][0];
        accessor["count"] = 2;
        m_document["accessors"].push_back(accessor);
        primitive_()["attributes"]["NORMAL"] = 1;
    });
}

TEST_F(gltf_loader_test, ReturnsNullForMissingOrMalformedFiles)
{
    EXPECT_EQ(resource::load_gltf(m_directory / "missing.gltf"), nullptr);

    auto const descriptor = write_();
    std::ofstream(m_directory / "mesh.gltf") << "{invalid json";
    EXPECT_EQ(resource::load_gltf(descriptor), nullptr);
}

TEST_F(gltf_loader_test, SkipsUnsupportedAttributesAndCleansUpFailedLoads)
{
    primitive_()["attributes"]["_UNUSED"] = 0;

    EXPECT_TRUE(resource::load_gltf(write_()));

    m_document["accessors"][0]["count"] = 100;

    EXPECT_FALSE(resource::load_gltf(write_()));

    m_document["accessors"][0]["count"] = 3;
    auto path                           = write_();

    auto first  = std::async(std::launch::async, [path] {
        return resource::load_gltf(path);
    });
    auto second = std::async(std::launch::async, [path] {
        return resource::load_gltf(path);
    });

    ASSERT_TRUE(first.get());
    ASSERT_TRUE(second.get());
}
}// namespace
