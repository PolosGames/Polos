///
/// Copyright (c) 2026 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/rendering/debug_draw.hpp"

#include "polos/rendering/rendering_api.hpp"

#include <glm/gtc/matrix_transform.hpp>

namespace polos::rendering
{
namespace
{

void enqueue(debug_primitive t_primitive, glm::vec3 t_position, glm::quat t_rotation, glm::vec3 t_scale, glm::vec4 t_color)
{
    rendering_api::get().get_debug_draw_queue().push(
        t_primitive, debug_instance{
                         .transform = glm::translate(glm::mat4{1.0F}, t_position) * glm::mat4_cast(t_rotation) * glm::scale(glm::mat4{1.0F}, t_scale),
                         .color     = t_color,
                     });
}

}// namespace

void debug_draw::sphere(glm::vec3 t_position, float t_radius, glm::vec4 t_color)
{
    enqueue(debug_primitive::kSphere, t_position, glm::quat{1.0F, 0.0F, 0.0F, 0.0F}, glm::vec3{t_radius}, t_color);
}

void debug_draw::circle(glm::vec3 t_position, glm::quat t_rotation, float t_radius, glm::vec4 t_color)
{
    enqueue(debug_primitive::kCircle, t_position, t_rotation, glm::vec3{t_radius}, t_color);
}

void debug_draw::cube(glm::vec3 t_position, glm::quat t_rotation, glm::vec3 t_size, glm::vec4 t_color)
{
    enqueue(debug_primitive::kCube, t_position, t_rotation, t_size, t_color);
}

}// namespace polos::rendering
