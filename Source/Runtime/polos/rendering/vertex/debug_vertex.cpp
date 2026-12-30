///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/rendering/vertex/debug_vertex.hpp"

namespace polos::rendering
{
auto debug_vertex::create_vertex_input_description() -> vertex_input_description
{
    vertex_input_description description;

    description.attributes.reserve(2U);

    VkVertexInputBindingDescription const main_binding{
        .binding   = 0U,
        .stride    = sizeof(debug_vertex),
        .inputRate = VK_VERTEX_INPUT_RATE_VERTEX,
    };
    description.bindings.push_back(main_binding);

    {
        VkVertexInputAttributeDescription const attr{
            .location = 0U,
            .binding  = 0U,
            .format   = VK_FORMAT_R32G32B32_SFLOAT,
            .offset   = offsetof(debug_vertex, position),
        };
        description.attributes.push_back(attr);
    }

    {
        VkVertexInputAttributeDescription const attr{
            .location = 1U,
            .binding  = 0U,
            .format   = VK_FORMAT_R32G32B32_SFLOAT,
            .offset   = offsetof(debug_vertex, color),
        };
        description.attributes.push_back(attr);
    }

    return description;
}
}// namespace polos::rendering
