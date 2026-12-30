///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/core/main_loop.hpp"

#include "polos/communication/event_bus.hpp"
#include "polos/core/events/end_frame.hpp"
#include "polos/core/events/engine_terminate.hpp"
#include "polos/core/events/engine_update.hpp"
#include "polos/ecs/system_registry.hpp"
#include "polos/ecs/systems/camera_view_projection_system.hpp"
#include "polos/ecs/systems/editor_camera_system.hpp"
#include "polos/ecs/systems/light_collection_system.hpp"
#include "polos/ecs/systems/mesh_instance_sync_system.hpp"
#include "polos/input/events/process_input.hpp"
#include "polos/logging/log_macros.hpp"
#include "polos/platform/events/window_close.hpp"
#include "polos/platform/platform_manager.hpp"
#include "polos/rendering/events/render_update.hpp"
#include "polos/rendering/rendering_api.hpp"
#include "polos/scene/scene.hpp"
#include "polos/scene/scene_manager.hpp"
#include "polos/utils/profiling.hpp"
#include "polos/utils/time.hpp"

#include <chrono>
#include <cmath>
#include <cstdint>
#include <thread>

namespace polos::core
{

main_loop::main_loop()
{
    LogInfo("MainLoop constructed!");

    using namespace polos::communication;

    subscribe<platform::window_close>([this](platform::window_close&) {
        on_window_close_();
    });

    subscribe<engine_terminate>([this](engine_terminate&) {
        on_engine_terminate_();
    });
}

void main_loop::run() const
{
    time_point start = utils::get_time_now();
#if !defined(ENABLE_PROFILING)
    // constexpr std::int32_t const kTargetFrames{120};
    // constexpr Duration const     kTimestep{1_sec / kTargetFrames};
#endif

    ecs::system_registry& systems = ecs::system_registry::get();
    systems.register_system([system = ecs::editor_camera_system{}](scene::scene* t_scene, float t_delta_time) mutable {
        system.update(t_scene, t_delta_time, platform::platform_manager::get().get_main_window());
    });
    systems.register_system([system = ecs::camera_view_projection_system{}](scene::scene* t_scene, float) mutable {
        system.update(t_scene);
    });
    systems.register_system([system = ecs::mesh_instance_sync_system{}](scene::scene* t_scene, float) mutable {
        system.update(t_scene);
    });
    systems.register_system([system = ecs::light_collection_system{}](scene::scene* t_scene, float) mutable {
        system.update(t_scene);
    });

    while (m_is_running)
    {
        POLOS_PROFILE_ZONE("Engine frame");
        auto const current_time       = utils::get_time_now();
        auto const delta_time_in_secs = utils::convert_to_seconds(current_time - start);
        start                         = current_time;

        {
            POLOS_PROFILE_ZONE("Engine update callbacks");
            communication::dispatch_now<engine_update>(delta_time_in_secs);
        }
        if (!m_is_running)
        {
            break;
        }
        auto* scene = scene::scene_manager::get().get_current_scene();
        {
            POLOS_PROFILE_ZONE("ECS system updates");
            systems.update_all(scene, delta_time_in_secs);
        }

        auto const frame_ready = rendering::rendering_api::get().begin_frame() != nullptr;
        if (nullptr != scene)
        {
            scene->clear_dirty_entities();
        }
        if (frame_ready)
        {
            {
                POLOS_PROFILE_ZONE("Render update callbacks");
                communication::dispatch_now<rendering::render_update>(delta_time_in_secs);
            }

            rendering::rendering_api::get().end_frame();
            POLOS_PROFILE_FRAME();
            communication::dispatch_now<end_frame>();
        }

        {
            POLOS_PROFILE_ZONE("Deferred events and input");
            platform::platform_manager::get().process_window_events(!frame_ready);
            communication::dispatch_now<input::process_input>();
            communication::dispatch_deferred_events();
        }


#if !defined(ENABLE_PROFILING)
        // auto const amount_time = utils::GetTimeNow() - start;
        // if (amount_time < kTimestep)
        // {
        //     POLOS_PROFILE_ZONE("120 FPS limiter sleep");
        //     std::this_thread::sleep_for(kTimestep - amount_time);
        // }
#endif
    }

#if !defined(ENABLE_PROFILING)
    // std::this_thread::sleep_for(std::chrono::seconds(1));
#endif
}

void main_loop::on_window_close_()
{
    m_is_running = false;
}

void main_loop::on_engine_terminate_()
{
    m_is_running = false;
}

}// namespace polos::core
