#include "polos/rendering/debug_draw.hpp"
#include "polos/rendering/passes/debug_geometry.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <set>
#include <utility>
#include <vector>

namespace polos::rendering
{
namespace
{

auto check_line_geometry(detail::debug_geometry const& t_geometry) -> std::vector<std::vector<std::size_t>>
{
    EXPECT_FALSE(t_geometry.vertices.empty());
    EXPECT_EQ(t_geometry.indices.size() % 2U, 0U);
    std::vector<std::vector<std::size_t>>             neighbours(t_geometry.vertices.size());
    std::set<std::pair<std::uint16_t, std::uint16_t>> edges;
    for (std::size_t i{0U}; i + 1U < t_geometry.indices.size(); i += 2U)
    {
        auto const a = t_geometry.indices[i];
        auto const b = t_geometry.indices[i + 1U];
        EXPECT_LT(a, t_geometry.vertices.size());
        EXPECT_LT(b, t_geometry.vertices.size());
        if (a >= t_geometry.vertices.size() || b >= t_geometry.vertices.size())
        {
            continue;
        }
        EXPECT_GT(glm::distance(t_geometry.vertices[a].position, t_geometry.vertices[b].position), 0.001F);
        EXPECT_TRUE(edges.emplace(std::min(a, b), std::max(a, b)).second);
        neighbours[a].push_back(b);
        neighbours[b].push_back(a);
    }
    return neighbours;
}

auto connected_components(std::vector<std::vector<std::size_t>> const& t_neighbours) -> std::vector<std::vector<std::size_t>>
{
    std::vector<std::vector<std::size_t>> components;
    std::vector<bool>                     visited(t_neighbours.size());
    for (std::size_t i{0U}; i < visited.size(); ++i)
    {
        if (visited[i])
        {
            continue;
        }
        auto&                    component = components.emplace_back();
        std::vector<std::size_t> pending{i};
        visited[i] = true;
        while (!pending.empty())
        {
            auto const vertex = pending.back();
            pending.pop_back();
            component.push_back(vertex);
            for (auto const neighbour : t_neighbours[vertex])
            {
                if (!visited[neighbour])
                {
                    visited[neighbour] = true;
                    pending.push_back(neighbour);
                }
            }
        }
    }
    return components;
}

TEST(DebugGeometryTest, CubeHasExactlyTwelveEdgesWithoutFaceDiagonals)
{
    auto const geometry = detail::create_debug_cube_geometry();
    ASSERT_EQ(geometry.vertices.size(), 8U);
    ASSERT_EQ(geometry.indices.size(), 24U);
    auto const neighbours = check_line_geometry(geometry);
    EXPECT_EQ(connected_components(neighbours).size(), 1U);

    for (std::size_t i{0U}; i < geometry.vertices.size(); ++i)
    {
        auto const position = geometry.vertices[i].position;
        EXPECT_FLOAT_EQ(glm::abs(position.x), 0.5F);
        EXPECT_FLOAT_EQ(glm::abs(position.y), 0.5F);
        EXPECT_FLOAT_EQ(glm::abs(position.z), 0.5F);
        EXPECT_EQ(neighbours[i].size(), 3U);
        for (auto const neighbour : neighbours[i])
        {
            EXPECT_FLOAT_EQ(glm::distance(position, geometry.vertices[neighbour].position), 1.0F);
        }
    }
}

TEST(DebugGeometryTest, CircleIsOneClosedUnitRingInTheXyPlane)
{
    auto const geometry   = detail::create_debug_circle_geometry();
    auto const neighbours = check_line_geometry(geometry);
    EXPECT_EQ(connected_components(neighbours).size(), 1U);
    for (std::size_t i{0U}; i < geometry.vertices.size(); ++i)
    {
        EXPECT_EQ(neighbours[i].size(), 2U);
        EXPECT_NEAR(glm::length(geometry.vertices[i].position), 1.0F, 0.00001F);
        EXPECT_FLOAT_EQ(geometry.vertices[i].position.z, 0.0F);
    }
}

TEST(DebugGeometryTest, SphereContainsThreeClosedOrthogonalUnitRings)
{
    auto const geometry   = detail::create_debug_sphere_geometry();
    auto const neighbours = check_line_geometry(geometry);
    auto const components = connected_components(neighbours);
    ASSERT_EQ(components.size(), 3U);
    for (std::size_t i{0U}; i < geometry.vertices.size(); ++i)
    {
        EXPECT_EQ(neighbours[i].size(), 2U);
        EXPECT_NEAR(glm::length(geometry.vertices[i].position), 1.0F, 0.00001F);
    }

    std::array<bool, 3U> planes{};
    for (auto const& component : components)
    {
        EXPECT_GE(component.size(), 8U);
        std::size_t planar_axes{0U};
        for (glm::length_t axis{0}; axis < 3; ++axis)
        {
            bool const in_plane = std::ranges::all_of(component, [&](auto t_vertex) {
                return glm::abs(geometry.vertices[t_vertex].position[axis]) < 0.00001F;
            });
            if (in_plane)
            {
                EXPECT_FALSE(planes[static_cast<std::size_t>(axis)]);
                planes[static_cast<std::size_t>(axis)] = true;
                ++planar_axes;
            }
        }
        EXPECT_EQ(planar_axes, 1U);
    }
    EXPECT_TRUE(std::ranges::all_of(planes, [](bool t_plane) {
        return t_plane;
    }));
}

TEST(DebugDrawQueueTest, ClearingAFrameRemovesEveryPrimitiveAndRetainsStorage)
{
    debug_draw_queue                              queue;
    debug_instance const                          instance{.color = {1.0F, 0.0F, 0.0F, 1.0F}};
    std::array<std::size_t, kDebugPrimitiveCount> capacities{};
    for (std::size_t i{0U}; i < kDebugPrimitiveCount; ++i)
    {
        queue.push(static_cast<debug_primitive>(i), instance);
        ASSERT_EQ(queue.batches[i].size(), 1U);
        EXPECT_EQ(queue.batches[i].front().color, instance.color);
        capacities[i] = queue.batches[i].capacity();
    }
    queue.clear();
    for (std::size_t i{0U}; i < kDebugPrimitiveCount; ++i)
    {
        EXPECT_TRUE(queue.batches[i].empty());
        EXPECT_EQ(queue.batches[i].capacity(), capacities[i]);
    }
}

}// namespace
}// namespace polos::rendering
