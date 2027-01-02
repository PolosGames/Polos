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

namespace tetris
{
namespace
{
class tetris : public polos::app::base_live_layer
{
public:
    void create() override
    {
        PL_SUBSCRIBE_TO_EVENT_MEMBER_FN(polos::core::engine_update, update);
        PL_SUBSCRIBE_TO_EVENT_MEMBER_FN(polos::rendering::render_update, render);

        auto* scene = polos::scene::scene_manager::get().create_scene("Tetris", false);

        m_game.setup(scene);
    }

    void destroy() override
    {}

    [[nodiscard]] auto name() const -> char const* override
    {
        return "Tetris";
    }

    void update(polos::core::engine_update& t_event)
    {
        m_game.update(t_event.delta_time);
    }

    void render(polos::rendering::render_update& t_event) const
    {
        m_game.render(t_event.delta_time);
    }

private:
    game m_game;
};
}// namespace
}// namespace tetris

namespace polos::app
{
auto create_application(int /*t_argc*/, char** /*t_argv*/) -> i_live_layer*
{
    return new tetris::tetris();
}
}// namespace polos::app
