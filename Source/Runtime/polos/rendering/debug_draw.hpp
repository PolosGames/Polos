///
/// Copyright (c) 2026 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_DEBUG_DRAW_HPP
#define POLOS_RENDERING_DEBUG_DRAW_HPP

#include "polos/polos_api.hpp"

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

#include <array>
#include <cstddef>
#include <vector>

namespace polos::rendering
{

enum class debug_primitive : std::size_t
{
    kSphere,
    kCircle,
    kCube,
    kCount,
};

inline constexpr std::size_t kDebugPrimitiveCount = static_cast<std::size_t>(debug_primitive::kCount);

// Matches DebugInstance in debug_draw.vert (std430).
struct alignas(16) debug_instance
{
    glm::mat4 transform{1.0F};
    glm::vec4 color{1.0F};
};

struct debug_draw_queue
{
    std::array<std::vector<debug_instance>, kDebugPrimitiveCount> batches;

    void push(debug_primitive t_primitive, debug_instance const& t_instance)
    {
        batches[static_cast<std::size_t>(t_primitive)].push_back(t_instance);
    }

    void clear()
    {
        for (auto& batch : batches)
        {
            batch.clear();
        }
    }
};

// Submit on the main thread before EndFrame. Shapes last for one frame.
class POLOS_API debug_draw
{
public:
    static void sphere(glm::vec3 t_position, float t_radius, glm::vec4 t_color = glm::vec4{1.0F});

    // The unit circle lies in the XY plane, facing local +Z.
    static void circle(glm::vec3 t_position, glm::quat t_rotation, float t_radius, glm::vec4 t_color = glm::vec4{1.0F});

    // Size is the full extent along each local axis.
    static void cube(glm::vec3 t_position, glm::quat t_rotation, glm::vec3 t_size, glm::vec4 t_color = glm::vec4{1.0F});
};

}// namespace polos::rendering

#endif// POLOS_RENDERING_DEBUG_DRAW_HPP
