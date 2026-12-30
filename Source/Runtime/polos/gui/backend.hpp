///
/// Copyright (c) 2026 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_GUI_BACKEND_HPP
#define POLOS_GUI_BACKEND_HPP

#include "polos/polos_api.hpp"
#include "polos/resource/common.hpp"

#include <vulkan/vulkan.h>

#include <cstdint>

namespace polos::rendering
{
class command_buffer;
}

namespace polos::gui::backend
{
auto           initialize(VkRenderPass t_render_pass) -> bool;
auto           shutdown() -> void;
auto           begin_frame() -> void;
auto           record_draw_data(rendering::command_buffer& t_cmd_buf) -> void;
auto POLOS_API get_image_texture(resource::resource_id t_texture) -> std::uint64_t;
}// namespace polos::gui::backend

#endif// POLOS_GUI_BACKEND_HPP
