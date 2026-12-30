///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "game.hpp"

#include <polos/app/base_live_layer.hpp>
#include <polos/app/polos_main.hpp>
#include <polos/communication/event_bus.hpp>
#include <polos/core/events/engine_update.hpp>
#include <polos/rendering/events/render_update.hpp>
#include <polos/scene/scene.hpp>
#include <polos/scene/scene_manager.hpp>

namespace ctc
{
class Tetris : public polos::app::base_live_layer
{
public:
    void create() override
    {
        PL_SUBSCRIBE_TO_EVENT_MEMBER_FN(polos::core::engine_update, Update);
        PL_SUBSCRIBE_TO_EVENT_MEMBER_FN(polos::rendering::render_update, Render);

        auto* scene = polos::scene::scene_manager::get().create_scene("Tetris", false);

        game.Setup(scene);
    }

    void destroy() override
    {}

    [[nodiscard]] auto name() const -> char const* override
    {
        return "Tetris";
    }

    void Update(polos::core::engine_update& tEvent)
    {
        game.Update(tEvent.delta_time);
    }

    void Render(polos::rendering::render_update& tEvent)
    {
        game.Render(tEvent.delta_time);
    }

    Game game;
};
};// namespace ctc

namespace polos::app
{
auto create_application(int tArgc, char** tArgv) -> i_live_layer*
{
    return new ctc::Tetris();
}
}// namespace polos::app
