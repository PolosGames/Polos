///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/rendering/cache/material_cache.hpp"
#include "polos/rendering/cache/texture_cache.hpp"
#include "polos/rendering/compositor/render_compositor.hpp"
#include "polos/rendering/render_subsystem.hpp"
#include "polos/rendering/rendering_error_domain.hpp"
#include "polos/rendering/vk/vulkan_context.hpp"
#include "polos/rendering/vk/vulkan_device.hpp"
#include "polos/rendering/vk/vulkan_swapchain.hpp"

#include <gtest/gtest.h>

#include <array>
#include <memory>
#include <vector>

namespace polos::rendering
{
namespace
{
static_assert(render_subsystem<material_cache>);
static_assert(render_subsystem<vulkan_context>);
static_assert(render_subsystem<vulkan_device>);
static_assert(render_subsystem<vulkan_swapchain>);
static_assert(render_subsystem<render_compositor>);
static_assert(render_subsystem<texture_cache>);
static_assert(!render_subsystem<int>);

struct wrong_create_result
{
    struct creation_details
    {
    };

    auto create(creation_details const&) -> bool;
    auto destroy() -> void;
};

struct wrong_destroy_result
{
    struct creation_details
    {
    };

    auto create(creation_details const&) -> result<void>;
    auto destroy() -> result<void>;
};

static_assert(!render_subsystem<wrong_create_result>);
static_assert(!render_subsystem<wrong_destroy_result>);

struct test_subsystem
{
    struct creation_details
    {
        bool fail{false};
    };

    int               id;
    std::vector<int>& events;
    bool              live{false};

    auto create(creation_details const& t_details) -> result<void>
    {
        events.push_back(id);
        live = true;
        if (t_details.fail)
        {
            return error_type{rendering_errc::kFailedCreateShaderModule};
        }
        return {};
    }

    auto destroy() -> void
    {
        if (live)
        {
            events.push_back(-id);
            live = false;
        }
    }
};

auto expected_rollback_events(std::size_t t_failure_index) -> std::vector<int>
{
    std::vector<int> events;
    for (std::size_t i{0U}; i <= t_failure_index; ++i)
    {
        events.push_back(static_cast<int>(i + 1U));
    }

    for (std::size_t i{t_failure_index + 1U}; i > 0U; --i)
    {
        events.push_back(-static_cast<int>(i));
    }

    return events;
}

TEST(MaterialCacheTest, StoresMaterialByResourceId)
{
    material_cache cache;
    ASSERT_TRUE(cache.create({}).has_value());

    auto const* default_material = cache.get_material(kDefaultMaterial);
    ASSERT_NE(default_material, nullptr);
    EXPECT_EQ(default_material->base_color_texture, kDefaultTexture);

    material const input{
        .base_color_factor  = glm::vec4(0.5F, 1.0F, 1.0F, 1.0F),
        .base_color_texture = "texture.test"_sid,
        .tiling_factor      = 2.0F,
    };

    auto const  id       = cache.add_material("material.test"_sid, input);
    auto const* material = cache.get_material(id);
    ASSERT_NE(material, nullptr);
    EXPECT_EQ(material->base_color_factor, input.base_color_factor);
    EXPECT_EQ(material->base_color_texture, input.base_color_texture);
    EXPECT_FLOAT_EQ(material->tiling_factor, input.tiling_factor);

    cache.destroy();
    EXPECT_EQ(cache.get_material(id), nullptr);
}

TEST(render_subsystemTest, DetailsAreBuiltWhenDependenciesAreReady)
{
    std::vector<int> events;
    test_subsystem   first{1, events};
    test_subsystem   second{2, events};
    bool             details_built{false};
    std::array       entries{
        register_subsystem(
            first,
            [] {
                return test_subsystem::creation_details{};
            }),
        register_subsystem(second, [&] {
            details_built = true;
            EXPECT_TRUE(first.live);
            return test_subsystem::creation_details{};
        }),
    };

    EXPECT_FALSE(details_built);

    std::size_t initialized{0U};

    ASSERT_TRUE(create_subsystems(entries, initialized));
    EXPECT_TRUE(details_built);
    EXPECT_EQ(initialized, 2U);

    destroy_subsystems(entries, initialized);
    std::vector<int> const expected_events{1, 2, -2, -1};

    EXPECT_EQ(events, expected_events);
    EXPECT_EQ(initialized, 0U);
}

TEST(render_subsystemTest, FailureCleansPartialStateAndRollsBackEarlierEntries)
{
    // Exercise every failure position, including failure before any entry succeeds.
    for (std::size_t failure{0U}; failure < 3U; ++failure)
    {
        SCOPED_TRACE(failure);

        std::vector<int> events;
        test_subsystem   first{1, events};
        test_subsystem   second{2, events};
        test_subsystem   third{3, events};
        std::array       entries{
            register_subsystem(
                first,
                [failure] {
                    return test_subsystem::creation_details{failure == 0U};
                }),
            register_subsystem(
                second,
                [failure] {
                    return test_subsystem::creation_details{failure == 1U};
                }),
            register_subsystem(third, [failure] {
                return test_subsystem::creation_details{failure == 2U};
            }),
        };

        std::size_t initialized{0U};
        auto        result = create_subsystems(entries, initialized);
        ASSERT_FALSE(result);
        EXPECT_TRUE(result.error() == make_error_code(rendering_errc::kFailedCreateShaderModule));
        EXPECT_EQ(initialized, 0U);
        EXPECT_FALSE(first.live);
        EXPECT_FALSE(second.live);
        EXPECT_FALSE(third.live);

        auto const expected = expected_rollback_events(failure);
        EXPECT_EQ(events, expected);

        destroy_subsystems(entries, initialized);
        EXPECT_EQ(events, expected);
    }
}

TEST(render_subsystemTest, SupportsMoveOnlyFactoriesAndRepeatedLifecycle)
{
    std::vector<int> events;
    test_subsystem   subsystem{1, events};
    std::array       entries{
        register_subsystem(subsystem, [details = std::make_unique<test_subsystem::creation_details>()] {
            return *details;
        }),
    };

    std::size_t initialized{0U};

    ASSERT_TRUE(create_subsystems(entries, initialized));
    ASSERT_TRUE(create_subsystems(entries, initialized));

    destroy_subsystems(entries, initialized);
    destroy_subsystems(entries, initialized);

    ASSERT_TRUE(create_subsystems(entries, initialized));

    destroy_subsystems(entries, initialized);

    std::vector<int> const expected_events{1, -1, 1, -1};

    EXPECT_EQ(events, expected_events);
}

TEST(render_subsystemTest, CanRetryAfterFailure)
{
    std::vector<int> events;
    test_subsystem   subsystem{1, events};
    bool             fail{true};
    std::array       entries{
        register_subsystem(subsystem, [&] {
            return test_subsystem::creation_details{fail};
        }),
    };

    std::size_t initialized{0U};

    ASSERT_FALSE(create_subsystems(entries, initialized));

    fail = false;

    ASSERT_TRUE(create_subsystems(entries, initialized));

    destroy_subsystems(entries, initialized);

    std::vector<int> const expected_events{1, -1, 1, -1};

    EXPECT_EQ(events, expected_events);
}

TEST(render_subsystemTest, EmptyRegistrySucceeds)
{
    std::array<subsystem_entry, 0U> entries;
    std::size_t                     initialized{0U};

    EXPECT_TRUE(create_subsystems(entries, initialized));

    destroy_subsystems(entries, initialized);

    EXPECT_EQ(initialized, 0U);
}

}// namespace
}// namespace polos::rendering
