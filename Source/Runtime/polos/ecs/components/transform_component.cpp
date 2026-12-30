///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/ecs/components/transform_component.hpp"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

namespace polos::ecs
{

void transform_component::translate(glm::vec3 const& t_translation)
{
    position += t_translation;
}

void transform_component::rotate(glm::vec3 const& t_rotation)
{
    rotation += t_rotation;
}

auto transform_component::get_local_transform() const -> glm::mat4
{
    auto const translation = glm::translate(glm::mat4{1.0F}, position);
    auto const orientation = glm::mat4_cast(glm::quat{glm::radians(rotation)});
    return glm::scale(translation * orientation, glm::vec3{scale});
}

}// namespace polos::ecs
