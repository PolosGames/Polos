///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/filesystem/file.hpp"
#include "polos/filesystem/file_manip.hpp"

#include <gtest/gtest.h>

#include <array>
#include <chrono>
#include <filesystem>
#include <fstream>

namespace
{
TEST(FileManipTestFixture, OpenAndReadWhenCorrectFileName)
{
    auto file = polos::fs::read_file("test_file.test"_path);

    ASSERT_TRUE(file);

    polos::fs::file const& test_file = file.value();

    EXPECT_STREQ(test_file.stem_name.c_str(), "test_file");
    EXPECT_EQ(test_file.size, 513U);
    EXPECT_EQ(test_file.uncompressed_size, 513U);
    ASSERT_EQ(test_file.data.size(), 513U);

    char const first_letter = static_cast<char>(test_file.data[0]);

    EXPECT_EQ(first_letter, 'L');
}

TEST(FileManipTestFixture, OpenAndReadWhenIncorrectFileName)
{
    auto file = polos::fs::read_file("test_fle.test"_path);

    EXPECT_FALSE(file);
}

class binary_file_test : public ::testing::Test
{
protected:
    void SetUp() override
    {
        m_directory = std::filesystem::temp_directory_path() / ("polos-files-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        std::filesystem::create_directory(m_directory);
    }

    void TearDown() override
    {
        std::filesystem::remove_all(m_directory);
    }

    std::filesystem::path m_directory;
};

TEST_F(binary_file_test, PreservesBinaryBytesAndCustomMetadata)
{
    std::array<unsigned char, 6U> const expected{0x00, 0x0A, 0x0D, 0x1A, 0x80, 0xFF};
    auto const                          path = m_directory / "payload.bin";
    {
        std::ofstream output{path, std::ios::binary};
        output.write(reinterpret_cast<char const*>(expected.data()), expected.size());
        ASSERT_TRUE(output);
    }

    auto const result = polos::fs::read_file("custom payload", path);

    ASSERT_TRUE(result);
    EXPECT_EQ(result->custom_name, "custom payload");
    EXPECT_EQ(result->stem_name, "payload");
    EXPECT_EQ(result->path, path);
    EXPECT_EQ(result->size, expected.size());
    EXPECT_EQ(result->uncompressed_size, expected.size());
    ASSERT_EQ(result->data.size(), expected.size());

    for (std::size_t i{0U}; i < expected.size(); ++i)
    {
        SCOPED_TRACE(i);
        EXPECT_EQ(std::to_integer<unsigned char>(result->data[i]), expected[i]);
    }
}

TEST_F(binary_file_test, EmptyFileIsASuccessfulEmptyBuffer)
{
    auto const path = m_directory / "empty.bin";
    {
        std::ofstream output{path, std::ios::binary};
        ASSERT_TRUE(output);
    }

    auto const result = polos::fs::read_file(path);

    ASSERT_TRUE(result);
    EXPECT_EQ(result->custom_name, "empty.bin");
    EXPECT_EQ(result->size, 0U);
    EXPECT_EQ(result->uncompressed_size, 0U);
    EXPECT_TRUE(result->data.empty());
}

}// namespace
