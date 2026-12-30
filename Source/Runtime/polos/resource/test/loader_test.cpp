#include "polos/rendering/resources/image_data.hpp"
#include "polos/resource/image/image_loader.hpp"
#include "polos/resource/storage.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <span>
#include <vector>

namespace
{
class image_loader_test : public ::testing::Test
{
protected:
    std::filesystem::path m_directory;

    void SetUp() override
    {
        static std::atomic<unsigned> s_serial{};
        m_directory = std::filesystem::temp_directory_path() /
                      ("polos-image-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + "-" + std::to_string(s_serial++));
        std::filesystem::create_directory(m_directory);
    }

    void TearDown() override
    {
        std::filesystem::remove_all(m_directory);
    }
};

TEST_F(image_loader_test, DecodesRgbaPixelsWithBottomRowFirst)
{
    // Two rows in a top-left-origin TGA, stored in BGRA byte order.
    std::array<unsigned char, 18> header{};
    header[2]  = 2;// Uncompressed true-color image.
    header[12] = 1;
    header[14] = 2;
    header[16] = 32;
    header[17] = 0x28;
    std::array<unsigned char, 4> const top_pixel{0x33, 0x22, 0x11, 0xFF};
    std::array<unsigned char, 4> const bottom_pixel{0x66, 0x55, 0x44, 0x80};
    std::array<unsigned char, 8> const expected{0x44, 0x55, 0x66, 0x80, 0x11, 0x22, 0x33, 0xFF};

    auto const path = m_directory / "pixel.tga";
    {
        std::ofstream file(path, std::ios::binary);
        file.write(reinterpret_cast<char const*>(header.data()), static_cast<std::streamsize>(header.size()));
        file.write(reinterpret_cast<char const*>(top_pixel.data()), static_cast<std::streamsize>(top_pixel.size()));
        file.write(reinterpret_cast<char const*>(bottom_pixel.data()), static_cast<std::streamsize>(bottom_pixel.size()));
    }

    auto const image = polos::resource::image::load_image(path);

    ASSERT_NE(image, nullptr);
    EXPECT_EQ(image->width, 1);
    EXPECT_EQ(image->height, 2);
    EXPECT_EQ(image->components, 4);
    ASSERT_EQ(image->data.size(), expected.size());
    for (std::size_t i{0U}; i < expected.size(); ++i)
    {
        EXPECT_EQ(image->data[i], expected[i]) << "RGBA byte " << i;
    }
}

TEST_F(image_loader_test, ExpandsRgbAndGrayscaleInputsToCompleteRgbaBuffers)
{
    struct fixture
    {
        char const*                  name;
        unsigned char                image_type;
        unsigned char                bits_per_pixel;
        unsigned char                descriptor;
        std::vector<unsigned char>   source;
        std::array<unsigned char, 8> expected;
    };

    std::array<fixture, 3> const fixtures{
        fixture{
            .name           = "rgb",
            .image_type     = 2,
            .bits_per_pixel = 24,
            .descriptor     = 0x20,
            .source         = {0x33, 0x22, 0x11, 0x66, 0x55, 0x44},
            .expected       = {0x11, 0x22, 0x33, 0xFF, 0x44, 0x55, 0x66, 0xFF},
        },
        fixture{
            .name           = "gray",
            .image_type     = 3,
            .bits_per_pixel = 8,
            .descriptor     = 0x20,
            .source         = {0x22, 0x66},
            .expected       = {0x22, 0x22, 0x22, 0xFF, 0x66, 0x66, 0x66, 0xFF},
        },
        fixture{
            .name           = "gray-alpha",
            .image_type     = 3,
            .bits_per_pixel = 16,
            .descriptor     = 0x28,
            .source         = {0x22, 0x80, 0x66, 0x40},
            .expected       = {0x22, 0x22, 0x22, 0x80, 0x66, 0x66, 0x66, 0x40},
        },
    };

    for (auto const& fixture : fixtures)
    {
        SCOPED_TRACE(fixture.name);
        // Two adjacent pixels expose both incorrect lengths and incorrect channel strides.
        std::array<unsigned char, 18> header{};
        header[2]       = fixture.image_type;
        header[12]      = 2;
        header[14]      = 1;
        header[16]      = fixture.bits_per_pixel;
        header[17]      = fixture.descriptor;
        auto const path = m_directory / (std::string(fixture.name) + ".tga");
        {
            std::ofstream file(path, std::ios::binary);
            file.write(reinterpret_cast<char const*>(header.data()), static_cast<std::streamsize>(header.size()));
            file.write(reinterpret_cast<char const*>(fixture.source.data()), static_cast<std::streamsize>(fixture.source.size()));
        }

        auto const image = polos::resource::image::load_image(path);
        ASSERT_NE(image, nullptr);
        EXPECT_EQ(image->width, 2);
        EXPECT_EQ(image->height, 1);
        EXPECT_EQ(image->components, 4);
        ASSERT_EQ(image->data.size(), fixture.expected.size());
        for (std::size_t i = 0; i < fixture.expected.size(); ++i)
        {
            EXPECT_EQ(image->data[i], fixture.expected[i]) << "byte " << i;
        }
    }
}

TEST_F(image_loader_test, ReturnsNullForMissingOrMalformedImages)
{
    EXPECT_EQ(polos::resource::image::load_image(m_directory / "missing.png"), nullptr);

    auto const path = m_directory / "invalid.png";
    {
        std::ofstream file(path);
        file << "not an image";
    }

    EXPECT_EQ(polos::resource::image::load_image(path), nullptr);
}

TEST_F(image_loader_test, DecodesMemoryIntoRgbaWithBottomRowFirst)
{
    std::array<std::uint8_t, 26> encoded{};
    encoded[2]  = 2;
    encoded[12] = 1;
    encoded[14] = 2;
    encoded[16] = 32;
    encoded[17] = 0x28;
    std::array<std::uint8_t, 8> const pixels{0x33, 0x22, 0x11, 0xFF, 0x66, 0x55, 0x44, 0x80};
    std::copy(pixels.begin(), pixels.end(), encoded.begin() + 18);

    auto const image = polos::resource::image::load_image(std::as_bytes(std::span(encoded)));

    ASSERT_NE(image, nullptr);
    EXPECT_EQ(image->width, 1);
    EXPECT_EQ(image->height, 2);
    EXPECT_EQ(image->components, 4);
    std::array<std::uint8_t, 8> const expected{0x44, 0x55, 0x66, 0x80, 0x11, 0x22, 0x33, 0xFF};
    ASSERT_EQ(image->data.size(), expected.size());
    EXPECT_TRUE(std::equal(image->data.begin(), image->data.end(), expected.begin()));
}

TEST(ResourceStorageTest, ReportsInsertionSuccessAndDuplicateKeys)
{
    polos::resource::storage<int> storage;
    auto                          resource = std::make_shared<int>(42);

    EXPECT_TRUE(storage.add("resource"_sid, resource));

    EXPECT_FALSE(storage.add("resource"_sid, resource));
    EXPECT_EQ(storage.get("resource"_sid), resource);
    EXPECT_EQ(storage.get("missing"_sid), nullptr);
}

TEST(ResourceStorageTest, RejectsNullAndDuplicateValuesWithoutReplacingExistingResources)
{
    polos::resource::storage<int> storage;
    auto const                    original    = std::make_shared<int>(12);
    auto const                    replacement = std::make_shared<int>(99);
    ASSERT_TRUE(storage.add("original"_sid, original));

    EXPECT_FALSE(storage.add("missing"_sid, nullptr));
    EXPECT_FALSE(storage.add("original"_sid, replacement));

    EXPECT_EQ(storage.get("missing"_sid), nullptr);
    EXPECT_EQ(storage.get("original"_sid), original);
    EXPECT_EQ(*storage.get("original"_sid), 12);
}

TEST(ResourceStorageTest, ClearReleasesOwnershipWhileExternalReferencesSurvive)
{
    polos::resource::storage<int> storage;
    auto                          owned    = std::make_shared<int>(24);
    std::weak_ptr<int> const      lifetime = owned;
    ASSERT_TRUE(storage.add("owned"_sid, owned));
    auto external = storage.get("owned"_sid);
    owned.reset();

    storage.clear();
    storage.clear();

    EXPECT_EQ(storage.get("owned"_sid), nullptr);
    ASSERT_NE(external, nullptr);
    EXPECT_EQ(*external, 24);
    EXPECT_FALSE(lifetime.expired());

    external.reset();

    EXPECT_TRUE(lifetime.expired());
}

TEST(ResourceStorageTest, SwapExchangesCachesWithoutChangingResourceIdentity)
{
    polos::resource::storage<int> first;
    polos::resource::storage<int> second;
    auto const                    first_value  = std::make_shared<int>(17);
    auto const                    second_value = std::make_shared<int>(42);
    ASSERT_TRUE(first.add("first"_sid, first_value));
    ASSERT_TRUE(second.add("second"_sid, second_value));

    first.swap(second);

    EXPECT_EQ(first.get("first"_sid), nullptr);
    EXPECT_EQ(first.get("second"_sid), second_value);
    EXPECT_EQ(second.get("first"_sid), first_value);
    EXPECT_EQ(second.get("second"_sid), nullptr);

    first.swap(first);

    EXPECT_EQ(first.get("second"_sid), second_value);
}

}// namespace
