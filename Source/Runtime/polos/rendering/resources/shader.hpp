///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_SHADER_HPP
#define POLOS_RENDERING_SHADER_HPP

#include <vulkan/vulkan.h>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <span>

namespace polos::rendering
{

enum class shader_stage : std::uint8_t
{
    kVertex      = VK_SHADER_STAGE_VERTEX_BIT,
    kFragment    = VK_SHADER_STAGE_FRAGMENT_BIT,
    kCompute     = VK_SHADER_STAGE_COMPUTE_BIT,
    kGeometry    = VK_SHADER_STAGE_GEOMETRY_BIT,
    kTessControl = VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT,
    kTessEval    = VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT,
};

struct shader
{
    [[nodiscard]] static auto create(std::filesystem::path const& t_path, shader_stage t_stage) -> std::shared_ptr<shader>;
    [[nodiscard]] static auto create(std::span<std::byte const> t_data, shader_stage t_stage) -> std::shared_ptr<shader>;

    shader_stage   stage;
    VkShaderModule module{VK_NULL_HANDLE};
};

}// namespace polos::rendering

#endif// POLOS_RENDERING_SHADER_HPP
