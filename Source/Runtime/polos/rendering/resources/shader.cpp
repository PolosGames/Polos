///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/rendering/resources/shader.hpp"

#include "polos/filesystem/file_manip.hpp"
#include "polos/logging/log_macros.hpp"
#include "polos/rendering/vk/vulkan_device.hpp"

#include <cstring>
#include <vector>

namespace polos::rendering
{

auto shader::create(std::filesystem::path const& t_path, shader_stage const t_stage) -> std::shared_ptr<shader>
{
    auto file = fs::read_file(t_path);
    if (!file)
    {
        LogError("Failed to read shader file: {}", t_path.string());
        return nullptr;
    }
    return create(file->data, t_stage);
}

auto shader::create(std::span<std::byte const> t_data, shader_stage t_stage) -> std::shared_ptr<shader>
{
    if (t_data.empty() || t_data.size() % sizeof(std::uint32_t) != 0U)
    {
        LogError("Invalid SPIR-V size: {} bytes.", t_data.size());
        return nullptr;
    }

    // Vulkan expects word-aligned SPIR-V. The byte span may be unaligned.
    std::vector<std::uint32_t> code(t_data.size() / sizeof(std::uint32_t));
    std::memcpy(code.data(), t_data.data(), t_data.size());
    VkShaderModuleCreateInfo const create_info{
        .sType    = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .pNext    = nullptr,
        .flags    = 0U,
        .codeSize = t_data.size(),
        .pCode    = code.data(),
    };

    VkDevice const device  = vulkan_device::get().logi_device;
    auto           created = std::shared_ptr<shader>{new shader{.stage = t_stage}, [device](shader* t_shader) {
                                               vkDestroyShaderModule(device, t_shader->module, nullptr);
                                               delete t_shader;
                                                     }};

    VkResult const result = vkCreateShaderModule(device, &create_info, nullptr, &created->module);
    if (result != VK_SUCCESS)
    {
        created->module = VK_NULL_HANDLE;
        LogError("Failed to create shader module: VkResult {}.", static_cast<int>(result));
        return nullptr;
    }
    return created;
}

}// namespace polos::rendering
