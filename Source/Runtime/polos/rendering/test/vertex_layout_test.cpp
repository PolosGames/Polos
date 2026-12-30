#include "polos/rendering/vertex/mesh_vertex.hpp"
#include "polos/rendering/vertex/quad_vertex.hpp"

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <span>

namespace polos::rendering
{
namespace
{
struct expected_attribute
{
    std::uint32_t location;
    VkFormat      format;
    std::size_t   offset;
};

auto expect_vertex_layout(vertex_input_description const& t_layout, std::size_t t_stride, std::span<expected_attribute const> t_attributes) -> void
{
    ASSERT_EQ(t_layout.bindings.size(), 1U);
    EXPECT_EQ(t_layout.bindings[0].binding, 0U);
    EXPECT_EQ(t_layout.bindings[0].stride, t_stride);
    EXPECT_EQ(t_layout.bindings[0].inputRate, VK_VERTEX_INPUT_RATE_VERTEX);
    ASSERT_EQ(t_layout.attributes.size(), t_attributes.size());

    for (std::size_t i{0U}; i < t_attributes.size(); ++i)
    {
        SCOPED_TRACE(i);
        auto const& actual   = t_layout.attributes[i];
        auto const& expected = t_attributes[i];
        EXPECT_EQ(actual.binding, 0U);
        EXPECT_EQ(actual.location, expected.location);
        EXPECT_EQ(actual.format, expected.format);
        EXPECT_EQ(actual.offset, expected.offset);
        EXPECT_LT(actual.offset, t_stride);
    }
}

TEST(VertexLayoutTest, QuadInputsMatchShaderLocationsAndCpuMemberOffsets)
{
    std::array const expected{
        expected_attribute{0U, VK_FORMAT_R32G32B32_SFLOAT, offsetof(quad_vertex, position)},
        expected_attribute{1U, VK_FORMAT_R32G32_SFLOAT, offsetof(quad_vertex, tex_coord)},
    };

    auto const layout = quad_vertex::create_vertex_input_description();

    expect_vertex_layout(layout, sizeof(quad_vertex), expected);
}

TEST(VertexLayoutTest, PrimitiveInputsUseExpectedFormatsAndCpuMemberOffsets)
{
    std::array const expected{
        expected_attribute{0U, VK_FORMAT_R32G32B32_SFLOAT, offsetof(mesh_vertex, position)},
        expected_attribute{1U, VK_FORMAT_R32G32B32_SFLOAT, offsetof(mesh_vertex, normal)},
        expected_attribute{2U, VK_FORMAT_R32G32B32A32_SFLOAT, offsetof(mesh_vertex, tangent)},
        expected_attribute{3U, VK_FORMAT_R32G32_SFLOAT, offsetof(mesh_vertex, tex_coord)},
        expected_attribute{4U, VK_FORMAT_R32G32B32A32_SFLOAT, offsetof(mesh_vertex, color)},
    };

    auto const layout = mesh_vertex::create_vertex_input_description();

    expect_vertex_layout(layout, sizeof(mesh_vertex), expected);
}

}// namespace
}// namespace polos::rendering
