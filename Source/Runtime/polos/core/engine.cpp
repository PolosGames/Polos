///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/core/engine.hpp"

#include "polos/core/engine_layer.hpp"
#include "polos/core/main_loop.hpp"
#include "polos/ecs/system_registry.hpp"
#include "polos/logging/log_macros.hpp"
#include "polos/logging/logger.hpp"
#include "polos/platform/platform_manager.hpp"
#include "polos/rendering/rendering_api.hpp"
#include "polos/resource/resource_manager.hpp"
#include "polos/scene/scene_manager.hpp"
#include "polos/utils/assert.hpp"
#include "polos/utils/build_info.hpp"
#include "polos/utils/profiling.hpp"

#include <format>
#include <memory>
#include <string>

namespace polos::core
{

namespace
{

constexpr std::int32_t const kWidth{1660};
constexpr std::int32_t const kHeight{1150};

}// namespace

std::int32_t engine::run(app::i_live_layer* t_app_layer)
{
    std::string const build = utils::format_build_info(utils::get_build_info());
    LogInfo("Polos build {}", build);

    auto platform_manager = std::make_unique<platform::platform_manager>();

    PL_ASSERT(platform_manager->create_new_window(kWidth, kHeight, t_app_layer->name()), "Could not create the window.");

    auto scene_manager   = std::make_unique<scene::scene_manager>();
    auto system_registry = std::make_unique<ecs::system_registry>();
    auto rendering_api   = std::make_unique<rendering::rendering_api>(platform_manager->get_window_surface());

    auto& resources = resource::resource_manager::get();
    {
        POLOS_PROFILE_ZONE("Load resource catalog");
        resources.load_catalog();
    }

    std::unique_ptr<app::i_live_layer> core_layer{new engine_layer{}};
    std::unique_ptr<app::i_live_layer> app_layer{t_app_layer};
    core_layer->create();
    {
        POLOS_PROFILE_ZONE("Create application scene");
        app_layer->create();
    }

    main_loop{}.run();// NOLINT

    app_layer->destroy();
    core_layer->destroy();

    rendering_api->shutdown();
    resources.clear_cache();

    logging::flush_logger(LOG_CTX_APP);
    logging::flush_logger(LOG_CTX_POLLY);
    logging::flush_logger(LOG_CTX_POLOS);

    LogInfo("Polos exiting! Bye!");

    return 0;
}

}// namespace polos::core
