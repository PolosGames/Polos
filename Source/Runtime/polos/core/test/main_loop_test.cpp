#include "polos/communication/event_bus.hpp"
#include "polos/core/events/engine_terminate.hpp"
#include "polos/core/events/engine_update.hpp"
#include "polos/core/main_loop.hpp"
#include "polos/ecs/system_registry.hpp"
#include "polos/platform/events/window_close.hpp"

#include <gtest/gtest.h>

#include <cstdlib>

namespace polos::core
{
namespace
{

// The event bus retains callbacks; each child process owns one complete loop lifetime.
TEST(MainLoopTest, WindowCloseStopsBeforeFirstFrame)
{
    EXPECT_EXIT(
        {
            ecs::system_registry systems;
            main_loop            loop;
            communication::subscribe<engine_update>([](engine_update&) {
                std::exit(EXIT_FAILURE);
            });

            communication::dispatch_now<platform::window_close>(nullptr);
            loop.run();

            std::exit(EXIT_SUCCESS);
        },
        ::testing::ExitedWithCode(EXIT_SUCCESS), "");
}

TEST(MainLoopTest, EngineTerminateStopsBeforeFirstFrame)
{
    EXPECT_EXIT(
        {
            ecs::system_registry systems;
            main_loop            loop;
            communication::subscribe<engine_update>([](engine_update&) {
                std::exit(EXIT_FAILURE);
            });

            communication::dispatch_now<engine_terminate>();
            loop.run();

            std::exit(EXIT_SUCCESS);
        },
        ::testing::ExitedWithCode(EXIT_SUCCESS), "");
}

}// namespace
}// namespace polos::core
