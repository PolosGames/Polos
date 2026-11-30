///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/ecs/components/transform_component.hpp"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

namespace polos::ecs
{

void TransformComponent::Translate(glm::vec3 const& tTranslation)
{
    position += tTranslation;
}

void TransformComponent::Rotate(glm::vec3 const& tRotation)
{
    rotation += tRotation;
}

auto TransformComponent::GetLocalTransform() const -> glm::mat4
{
    auto const translation = glm::translate(glm::mat4{1.0F}, position);
    auto const orientation = glm::mat4_cast(glm::quat{glm::radians(rotation)});
    return glm::scale(translation * orientation, glm::vec3{scale});
}

}// namespace polos::ecs
