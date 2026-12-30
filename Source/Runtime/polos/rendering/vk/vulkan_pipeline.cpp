///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/rendering/vk/vulkan_pipeline.hpp"

#include "polos/rendering/vk/vulkan_device.hpp"

namespace polos::rendering
{

void vulkan_pipeline::reset(vulkan_pipeline& t_pipeline)
{
    if (t_pipeline.pipeline == VK_NULL_HANDLE && t_pipeline.layout == VK_NULL_HANDLE)
    {
        return;
    }

    VkDevice device = vulkan_device::get().logi_device;
    vkDestroyPipeline(device, t_pipeline.pipeline, nullptr);
    vkDestroyPipelineLayout(device, t_pipeline.layout, nullptr);

    t_pipeline = {};
}

}// namespace polos::rendering
