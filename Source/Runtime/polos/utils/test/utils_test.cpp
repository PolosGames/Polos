#include "polos/filesystem/filesystem_error_domain.hpp"
#include "polos/utils/constexpr_map.hpp"
#include "polos/utils/string_id.hpp"
#include "polos/utils/string_map.hpp"
#include "polos/utils/time.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <string>
#include <string_view>

namespace polos::utils
{
namespace
{
TEST(StringHashTest, MatchesKnownFnv1aVectors)
{
    struct hash_case
    {
        std::string_view input;
        std::uint64_t    expected;
    };

    constexpr std::array kCases{
        hash_case{"", 0xcbf29ce484222325ULL},
        hash_case{"a", 0xaf63dc4c8601ec8cULL},
        hash_case{"foobar", 0x85944171f73967e8ULL},
    };

    for (auto const& test_case : kCases)
    {
        SCOPED_TRACE(test_case.input);
        auto const actual = str_hash64(test_case.input);

        EXPECT_EQ(static_cast<std::uint64_t>(actual), test_case.expected);
        EXPECT_EQ(str_hash64_runtime(test_case.input), actual);
    }
}

TEST(StringHashTest, HashesTheEntireViewIncludingEmbeddedNulls)
{
    constexpr std::string_view kInput{"a\0b", 3U};

    auto const full_hash = str_hash64(kInput);

    EXPECT_EQ(full_hash, "a\0b"_sid);
    EXPECT_NE(full_hash, "a"_sid);
    EXPECT_NE(full_hash, "ab"_sid);
}

TEST(StringRegistryTest, LooksUpBuiltInIdsWithoutExplicitRegistration)
{
    EXPECT_EQ(get_string_from_id("Scene.slop"_sid), "Scene.slop");
    EXPECT_EQ(get_string_from_id("mesh.PolosDefaultQuad.part.0"_sid), "mesh.PolosDefaultQuad.part.0");
    EXPECT_EQ(get_string_from_id("WindowFramebufferResize"_sid), "WindowFramebufferResize");
}

TEST(StringRegistryTest, OwnsInputAndKeepsIdentityOnRepeatedRegistration)
{
    std::string input = "utils.registry.owned";
    auto const  id    = str_hash64_runtime(input);

    input.assign("overwritten source");
    auto const repeated = register_string("utils.registry.owned");

    EXPECT_EQ(id, "utils.registry.owned"_sid);
    EXPECT_EQ(repeated, id);
    EXPECT_EQ(get_string_from_id(id), "utils.registry.owned");
}

TEST(StringRegistryTest, ReturnedViewsRemainValidAfterMoreRegistrations)
{
    auto const  id            = register_string("utils.registry.stable-view");
    auto const  original      = get_string_from_id(id);
    auto const* original_data = original.data();

    for (unsigned i{0U}; i < 256U; ++i)
    {
        auto const registered = register_string("utils.registry.growth." + std::to_string(i));
        EXPECT_FALSE(get_string_from_id(registered).empty()) << i;
    }

    EXPECT_EQ(original, "utils.registry.stable-view");
    EXPECT_EQ(get_string_from_id(id).data(), original_data);
}

TEST(StringRegistryTest, UnknownIdsReturnAnEmptyView)
{
    auto const result = get_string_from_id("utils.registry.not-registered"_sid);

    EXPECT_TRUE(result.empty());
}

TEST(TimeConversionTest, ConvertsUnitsWithoutLosingIntegerPrecision)
{
    using namespace std::chrono;

    auto const milliseconds_result = convert_to_microseconds(milliseconds{1501});
    auto const seconds_result      = convert_to_microseconds(seconds{2});
    auto const minutes_result      = convert_to_microseconds(minutes{3});

    EXPECT_EQ(milliseconds_result.count(), 1'501'000);
    EXPECT_EQ(seconds_result.count(), 2'000'000);
    EXPECT_EQ(minutes_result.count(), 180'000'000);
    EXPECT_EQ(convert_to_microseconds(milliseconds{-2}).count(), -2'000);
    EXPECT_EQ(convert_to_microseconds(minutes{-1}).count(), -60'000'000);
    EXPECT_EQ(convert_to_microseconds(minutes{0}).count(), 0);
    EXPECT_EQ((2_ms).count(), 2'000);
    EXPECT_EQ((2_sec).count(), 2'000'000);
    EXPECT_EQ((3_min).count(), 180'000'000);
}

TEST(TimeConversionTest, ConvertsFractionalAndNegativeSeconds)
{
    struct conversion_case
    {
        std::chrono::microseconds input;
        float                     expected;
    };

    constexpr std::array kCases{
        conversion_case{std::chrono::microseconds{0}, 0.0F},
        conversion_case{std::chrono::microseconds{1'500'000}, 1.5F},
        conversion_case{std::chrono::microseconds{-500'000}, -0.5F},
    };

    for (auto const& test_case : kCases)
    {
        SCOPED_TRACE(test_case.input.count());
        auto const actual = convert_to_seconds(test_case.input);

        EXPECT_NEAR(actual, test_case.expected, 0.000001F);
    }
}

TEST(ConstexprMapTest, FindsBoundaryEntriesAndReportsMissingKeys)
{
    constexpr std::array    kEntries{pair{3, 30}, pair{5, 50}, pair{8, 80}};
    constexpr constexpr_map kMap{kEntries};

    auto const first   = kMap.at(3);
    auto const last    = kMap.at(8);
    auto const missing = kMap.at(99);

    ASSERT_TRUE(first);
    ASSERT_TRUE(last);
    EXPECT_EQ(*first, 30);
    EXPECT_EQ(*last, 80);
    ASSERT_FALSE(missing);
    EXPECT_TRUE(missing.error() == make_error_code(utils_errc::kValueNotFoundInMap));
}

TEST(ErrorCodeTest, EqualityDistinguishesDomainsAndCodes)
{
    auto const missing_file    = fs::make_error_code(fs::filesystem_errc::kFileWasNotFound);
    auto const same_file_error = fs::make_error_code(fs::filesystem_errc::kFileWasNotFound);
    auto const open_failure    = fs::make_error_code(fs::filesystem_errc::kFileOpenError);
    auto const missing_value   = make_error_code(utils_errc::kValueNotFoundInMap);

    EXPECT_TRUE(missing_file == same_file_error);
    EXPECT_TRUE(missing_file != open_failure);
    EXPECT_EQ(missing_file.code(), missing_value.code());
    EXPECT_TRUE(missing_file != missing_value);
    EXPECT_EQ(missing_file.domain().name(), "Filesystem");
    EXPECT_EQ(missing_file.message(), "Could not open file.");
    EXPECT_EQ(static_cast<std::string_view>(missing_file), missing_file.message());
}

}// namespace
}// namespace polos::utils
