///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_I_RENDER_CONTEXT_HPP
#define POLOS_RENDERING_I_RENDER_CONTEXT_HPP

#include "polos/platform/i_window_surface.hpp"
#include "polos/rendering/frame_statistics.hpp"
#include "polos/utils/error_code.hpp"

#include <vulkan/vulkan.h>

namespace polos::ecs
{
}// namespace polos::ecs

namespace polos::rendering
{

class command_buffer;

class i_render_context
{
public:
    virtual ~i_render_context() = default;

    virtual auto initialize(platform::i_window_surface&) -> result<void> = 0;
    virtual auto shutdown() -> result<void>                              = 0;

    virtual auto begin_frame() -> command_buffer* = 0;
    virtual auto end_frame() -> frame_statistics  = 0;
};

}// namespace polos::rendering

#endif// POLOS_RENDERING_I_RENDER_CONTEXT_HPP
