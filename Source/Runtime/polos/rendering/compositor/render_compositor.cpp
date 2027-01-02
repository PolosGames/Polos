///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/rendering/compositor/render_compositor.hpp"

#include "polos/logging/log_macros.hpp"
#include "polos/rendering/common.hpp"
#include "polos/rendering/push_constants/scene_info.hpp"
#include "polos/rendering/rendering_api.hpp"
#include "polos/rendering/rendering_error_domain.hpp"
#include "polos/rendering/resources/image.hpp"
#include "polos/rendering/resources/shader.hpp"
#include "polos/rendering/uniforms/camera_uniform.hpp"
#include "polos/rendering/vk/frame_data.hpp"
#include "polos/rendering/vk/vulkan_device.hpp"
#include "polos/rendering/vk/vulkan_profiling.hpp"
#include "polos/rendering/vk/vulkan_swapchain.hpp"
#include "polos/rendering/vk/vulkan_utils.hpp"
#include "polos/resource/resource_manager.hpp"
#include "polos/scene/scene.hpp"
#include "polos/scene/scene_manager.hpp"
#include "polos/utils/assert.hpp"

#include <span>
#include <utility>

namespace polos::rendering
{

auto render_compositor::create(creation_details const& /*t_details*/) -> result<void>
{
    auto const shaders_dir           = resource::resource_manager::get().root() / "Shaders";
    auto       vertex_shader         = shader::create(shaders_dir / "forward_shading.vert.spv", shader_stage::kVertex);
    auto       fragment_shader       = shader::create(shaders_dir / "forward_shading.frag.spv", shader_stage::kFragment);
    auto       compute_shader        = shader::create(shaders_dir / "main_compute.comp.spv", shader_stage::kCompute);
    auto       debug_vertex_shader   = shader::create(shaders_dir / "debug_draw.vert.spv", shader_stage::kVertex);
    auto       debug_fragment_shader = shader::create(shaders_dir / "debug_draw.frag.spv", shader_stage::kFragment);
    if (!vertex_shader || !fragment_shader || !compute_shader || !debug_vertex_shader || !debug_fragment_shader)
    {
        return error_type{rendering_errc::kFailedCreateShaderModule};
    }

    m_forward_vertex_shader   = std::move(vertex_shader);
    m_forward_fragment_shader = std::move(fragment_shader);
    m_main_compute_shader     = std::move(compute_shader);
    m_debug_vertex_shader     = std::move(debug_vertex_shader);
    m_debug_fragment_shader   = std::move(debug_fragment_shader);

    PL_ASSERT(create_targets_().has_value(), "Failed to create render compositor");

    std::array<buffer*, settings::kMaxFramesInFlight> camera_uniforms{};
    for (std::size_t i{0U}; i < m_camera_uniforms.size(); ++i)
    {
        m_camera_uniforms[i] = create_camera_uniform_buffer();
        camera_uniforms[i]   = m_camera_uniforms[i].get();
    }

    m_instance_buffer = buffer::create(
        buffer_description{
            .size                = ecs::settings::kMaxEntities * sizeof(mesh_instance),
            .usage               = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
            .residence           = memory_residence::kDevice,
            .host_access         = host_access_flags::kSeqWrite,
            .persistently_mapped = true,
            .resizable           = false,
        });
    PL_ASSERT(nullptr != m_instance_buffer, "Instance buffer could not be created");

    for (auto& buffer : m_light_instances)
    {
        buffer = buffer::create(
            buffer_description{
                .size                = ecs::settings::kMaxLights * sizeof(light_instance),
                .usage               = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                .residence           = memory_residence::kDevice,
                .host_access         = host_access_flags::kSeqWrite,
                .persistently_mapped = true,
                .resizable           = false,
            });
        PL_ASSERT(nullptr != buffer, "Light instance buffer could not be created");
    }

    m_forward_shading_pass = std::make_unique<forward_shading_pass>(m_forward_vertex_shader, m_forward_fragment_shader, m_main_compute_shader, camera_uniforms);
    m_forward_shading_pass->create_framebuffers(m_frame_targets, vulkan_swapchain::get().get_extent());

    m_debug_render_pass = std::make_unique<debug_render_pass>(m_debug_vertex_shader, m_debug_fragment_shader, camera_uniforms);
    m_debug_render_pass->create_framebuffers(m_frame_targets, vulkan_swapchain::get().get_extent());

    m_ui_render_pass = std::make_unique<ui_render_pass>();
    if (!m_ui_render_pass->create(m_frame_targets.front().color_img->format))
    {
        return error_type{rendering_errc::kFailedCreateGui};
    }

    return {};
}

auto render_compositor::destroy() -> void
{
    m_ui_render_pass.reset();
    m_debug_render_pass.reset();
    m_forward_shading_pass.reset();
    m_uploaded_camera_scenes.fill(nullptr);
    m_uploaded_camera_versions.fill(0U);
    for (auto& buffer : m_camera_uniforms)
    {
        buffer.reset();
    }
    m_instance_buffer.reset();
    for (auto& buffer : m_light_instances)
    {
        buffer.reset();
    }
    m_main_compute_shader.reset();
    m_debug_fragment_shader.reset();
    m_debug_vertex_shader.reset();
    m_forward_fragment_shader.reset();
    m_forward_vertex_shader.reset();
    release_targets_();
}

auto render_compositor::recreate_targets() -> result<void>
{
    m_ui_render_pass->release_framebuffers();
    m_debug_render_pass->release_framebuffers();
    m_forward_shading_pass.reset();
    release_targets_();
    PL_ASSERT(create_targets_().has_value(), "Failed to recreate render compositor");

    std::array<buffer*, settings::kMaxFramesInFlight> camera_uniforms{};
    for (std::size_t i{0U}; i < m_camera_uniforms.size(); ++i)
    {
        camera_uniforms[i] = m_camera_uniforms[i].get();
    }

    m_forward_shading_pass = std::make_unique<forward_shading_pass>(m_forward_vertex_shader, m_forward_fragment_shader, m_main_compute_shader, camera_uniforms);
    m_forward_shading_pass->create_framebuffers(m_frame_targets, vulkan_swapchain::get().get_extent());
    m_debug_render_pass->create_framebuffers(m_frame_targets, vulkan_swapchain::get().get_extent());
    return {};
}

auto render_compositor::prepare(frame_data const& t_frame_data) -> void
{
    POLOS_PROFILE_ZONE("Prepare render compositor");
    scene::scene* scene       = scene::scene_manager::get().get_current_scene();
    auto&         render_data = scene->get_render_data();

    if (m_uploaded_camera_scenes[t_frame_data.frame_slot] != scene || m_uploaded_camera_versions[t_frame_data.frame_slot] != render_data.camera_version)
    {
        m_camera_uniforms[t_frame_data.frame_slot]->write(&render_data.camera, sizeof(camera_uniform));
        m_uploaded_camera_scenes[t_frame_data.frame_slot]   = scene;
        m_uploaded_camera_versions[t_frame_data.frame_slot] = render_data.camera_version;
    }

    {
        POLOS_PROFILE_ZONE("Upload changed mesh instances");
        auto& changes = render_data.pending_mesh_uploads;
        POLOS_PROFILE_PLOT("Changed mesh instances", static_cast<std::int64_t>(changes.size()));

        for (auto const index : changes)
        {
            m_instance_buffer->write(&render_data.mesh_instances[index], sizeof(mesh_instance), index * sizeof(mesh_instance));
        }

        changes.clear();
    }

    auto&       light_buffer     = *m_light_instances[t_frame_data.frame_slot];
    auto const& scene_light_info = render_data.light_info;
    if (scene_light_info.light_count != 0U)
    {
        light_buffer.write(scene_light_info.light_instances.data(), scene_light_info.light_count * sizeof(light_instance));
    }

    m_forward_shading_pass->prepare(t_frame_data.frame_slot, m_instance_buffer->buf, light_buffer.buf);
}

auto render_compositor::record(frame_data& t_frame_data) -> int32_t
{
    POLOS_PROFILE_ZONE("Record render compositor");
    POLOS_PROFILE_GPU_ZONE(t_frame_data.current_cmd_buf.get_handle(), "GPU frame");
    frame_targets const& targets = m_frame_targets[t_frame_data.frame_slot];

    // RenderUpdate runs after Prepare(), so collect debug submissions here.
    m_debug_render_pass->prepare(t_frame_data.frame_slot, rendering_api::get().get_debug_draw_queue());

    scene::scene* scene = scene::scene_manager::get().get_current_scene();

    int32_t draw_calls{0};
    draw_calls += m_forward_shading_pass->record(
        forward_shading_pass::inputs{
            .frame_slot  = t_frame_data.frame_slot,
            .cmd_buf     = t_frame_data.current_cmd_buf,
            .render_area = vulkan_swapchain::get().get_render_area(),
            .extent      = to_extent_2d(t_frame_data.sc_image->extent),
            .scissor     = vulkan_swapchain::get().get_scissor(),
            .viewport    = vulkan_swapchain::get().get_viewport(),
            .slot_count  = scene->get_entity_pool_size(),
            .scene       = scene_info{.sky_light_index = scene->get_render_data().light_info.sky},
        });

    draw_calls += m_debug_render_pass->record({
        .frame_slot  = t_frame_data.frame_slot,
        .cmd_buf     = t_frame_data.current_cmd_buf,
        .render_area = vulkan_swapchain::get().get_render_area(),
        .scissor     = vulkan_swapchain::get().get_scissor(),
        .viewport    = vulkan_swapchain::get().get_viewport(),
    });

    targets.color_img->set_use({
        .layout   = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        .stages   = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
        .accesses = VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
    });

    {
        POLOS_PROFILE_ZONE("Record ImGui");
        POLOS_PROFILE_GPU_ZONE(t_frame_data.current_cmd_buf.get_handle(), "GPU ImGui");
        m_ui_render_pass->record({
            .frame_slot = t_frame_data.frame_slot,
            .cmd_buf    = t_frame_data.current_cmd_buf,
            .color_view = targets.color_img_view,
            .extent     = to_extent_2d(t_frame_data.sc_image->extent),
        });
    }

    targets.color_img->set_use({
        .layout   = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
        .stages   = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
        .accesses = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
    });

    {
        POLOS_PROFILE_ZONE("Record blit to swapchain");
        POLOS_PROFILE_GPU_ZONE(t_frame_data.current_cmd_buf.get_handle(), "GPU blit to swapchain");
        t_frame_data.sc_image->change_layout(t_frame_data.current_cmd_buf, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        t_frame_data.sc_image->blit_from(t_frame_data.current_cmd_buf, *targets.color_img);
        t_frame_data.sc_image->change_layout(t_frame_data.current_cmd_buf, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
    }

    return draw_calls;
}

auto render_compositor::create_targets_() -> result<void>
{
    if (!create_color_target_())
    {
        release_targets_();
        return error_type{rendering_errc::kFailedCreateColorTarget};
    }
    if (!create_depth_target_())
    {
        release_targets_();
        return error_type{rendering_errc::kFailedCreateDepthTarget};
    }

    return {};
}

auto render_compositor::release_targets_() -> void
{
    for (auto& target : m_frame_targets)
    {
        if (target.color_img_view != VK_NULL_HANDLE)
        {
            vkDestroyImageView(vulkan_device::get().logi_device, target.color_img_view, nullptr);
            target.color_img_view = VK_NULL_HANDLE;
        }
        if (target.depth_img_view != VK_NULL_HANDLE)
        {
            vkDestroyImageView(vulkan_device::get().logi_device, target.depth_img_view, nullptr);
            target.depth_img_view = VK_NULL_HANDLE;
        }
        target.color_img.reset();
        target.depth_img.reset();
    }
}

auto render_compositor::create_color_target_() -> bool
{
    VkImageUsageFlags usage{0U};
    usage |= VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    usage |= VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    usage |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

    image_description color_desc{
        .extent       = vulkan_swapchain::get().get_extent_3d(),
        .format       = kSceneColorFormat,
        .usage        = usage,
        .mip_levels   = 1U,
        .array_layers = 1U,
        .samples      = kSceneSampleCount,
    };

    for (auto& targets : m_frame_targets)
    {
        auto idx_res = image::create(color_desc);
        if (!idx_res)
        {
            LogError("Color image was not created.");
            return false;
        }
        targets.color_img      = std::move(idx_res);
        targets.color_img_view = util::create_image_view(targets.color_img->img, kSceneColorFormat, VK_IMAGE_ASPECT_COLOR_BIT);

        if (VK_NULL_HANDLE == targets.color_img_view)
        {
            return false;
        }
    }

    return true;
}

auto render_compositor::create_depth_target_() -> bool
{
    image_description depth_desc{
        .extent =
            {
                .width  = vulkan_swapchain::get().get_extent_3d().width,
                .height = vulkan_swapchain::get().get_extent_3d().height,
                .depth  = 1U,
            },
        .format       = kSceneDepthFormat,
        .usage        = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
        .mip_levels   = 1U,
        .array_layers = 1U,
        .samples      = kSceneSampleCount,
    };

    for (auto& target : m_frame_targets)
    {
        auto idx_res = image::create(depth_desc);
        if (!idx_res)
        {
            LogError("Depth image was not created.");
            return false;
        }

        target.depth_img      = std::move(idx_res);
        target.depth_img_view = util::create_image_view(target.depth_img->img, kSceneDepthFormat, VK_IMAGE_ASPECT_DEPTH_BIT);

        if (VK_NULL_HANDLE == target.depth_img_view)
        {
            return false;
        }
    }

    return true;
}

}// namespace polos::rendering
