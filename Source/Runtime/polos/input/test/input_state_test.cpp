///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/communication/event_bus.hpp"
#include "polos/core/events/end_frame.hpp"
#include "polos/input/events/key_press.hpp"
#include "polos/input/events/key_release.hpp"
#include "polos/input/events/mouse_input.hpp"
#include "polos/input/events/mouse_move.hpp"
#include "polos/input/events/process_input.hpp"
#include "polos/input/input_state.hpp"

#include <gtest/gtest.h>

#include <GLFW/glfw3.h>

namespace
{
namespace input = polos::input;
using namespace polos::communication;

class input_state_test : public ::testing::Test
{
protected:
    static void SetUpTestSuite()
    {
        input::initialize();
    }

    void SetUp() override
    {
        input::g_input_state = {};
    }
};

TEST_F(input_state_test, KeyEventsRetainEdgesUntilInputIsProcessed)
{
    dispatch_now<input::key_press>(GLFW_KEY_W);

    EXPECT_TRUE(input::is_key_down(GLFW_KEY_W));
    EXPECT_TRUE(input::is_key_pressed(GLFW_KEY_W));

    dispatch_now<input::process_input>();

    EXPECT_TRUE(input::is_key_down(GLFW_KEY_W));
    EXPECT_FALSE(input::is_key_pressed(GLFW_KEY_W));

    dispatch_now<input::key_release>(GLFW_KEY_W);

    EXPECT_FALSE(input::is_key_down(GLFW_KEY_W));
    EXPECT_TRUE(input::is_key_released(GLFW_KEY_W));

    dispatch_now<input::process_input>();

    EXPECT_FALSE(input::is_key_released(GLFW_KEY_W));
}

TEST_F(input_state_test, DeferredTapReportsBothEdgesInOneFrame)
{
    dispatch_defer<input::key_press>(GLFW_KEY_RIGHT);
    dispatch_defer<input::key_release>(GLFW_KEY_RIGHT);
    dispatch_now<input::process_input>();
    dispatch_deferred_events();

    EXPECT_FALSE(input::is_key_down(GLFW_KEY_RIGHT));
    EXPECT_TRUE(input::is_key_pressed(GLFW_KEY_RIGHT));
    EXPECT_TRUE(input::is_key_released(GLFW_KEY_RIGHT));

    dispatch_now<input::process_input>();

    EXPECT_FALSE(input::is_key_pressed(GLFW_KEY_RIGHT));
    EXPECT_FALSE(input::is_key_released(GLFW_KEY_RIGHT));
}

TEST_F(input_state_test, InvalidKeyCodesAreIgnored)
{
    for (auto const key : {GLFW_KEY_UNKNOWN, 512})
    {
        dispatch_now<input::key_press>(key);
        dispatch_now<input::key_release>(key);

        EXPECT_FALSE(input::is_key_down(key));
        EXPECT_FALSE(input::is_key_pressed(key));
        EXPECT_FALSE(input::is_key_released(key));
    }
}

TEST_F(input_state_test, MouseEventsUpdateButtonsAndResetMovementAtEndFrame)
{
    dispatch_now<input::mouse_move>(10.0, 20.0);
    dispatch_now<input::mouse_move>(13.0, 18.0);

    EXPECT_FLOAT_EQ(input::g_input_state.mouse_pos.x, 13.0F);
    EXPECT_FLOAT_EQ(input::g_input_state.mouse_pos.y, 18.0F);
    EXPECT_FLOAT_EQ(input::g_input_state.mouse_delta.x, 3.0F);
    EXPECT_FLOAT_EQ(input::g_input_state.mouse_delta.y, -2.0F);

    dispatch_now<input::mouse_input>(GLFW_MOUSE_BUTTON_RIGHT, GLFW_PRESS);

    EXPECT_TRUE(input::is_key_down(GLFW_MOUSE_BUTTON_RIGHT));

    dispatch_now<input::mouse_input>(GLFW_MOUSE_BUTTON_RIGHT, GLFW_RELEASE);

    EXPECT_FALSE(input::is_key_down(GLFW_MOUSE_BUTTON_RIGHT));

    dispatch_now<polos::core::end_frame>();

    EXPECT_FLOAT_EQ(input::g_input_state.mouse_delta.x, 0.0F);
    EXPECT_FLOAT_EQ(input::g_input_state.mouse_delta.y, 0.0F);
    EXPECT_FLOAT_EQ(input::g_input_state.mouse_pos.x, 13.0F);
    EXPECT_FLOAT_EQ(input::g_input_state.mouse_pos.y, 18.0F);
}

TEST_F(input_state_test, HeldKeyDoesNotGenerateAnotherPressUntilReleased)
{
    dispatch_now<input::key_press>(GLFW_KEY_A);
    dispatch_now<input::process_input>();

    dispatch_now<input::key_press>(GLFW_KEY_A);

    EXPECT_TRUE(input::is_key_down(GLFW_KEY_A));
    EXPECT_FALSE(input::is_key_pressed(GLFW_KEY_A));
    EXPECT_FALSE(input::is_key_released(GLFW_KEY_A));

    dispatch_now<input::key_release>(GLFW_KEY_A);
    dispatch_now<input::process_input>();
    dispatch_now<input::key_press>(GLFW_KEY_A);

    EXPECT_TRUE(input::is_key_pressed(GLFW_KEY_A));
    EXPECT_FALSE(input::is_key_released(GLFW_KEY_A));
}

TEST_F(input_state_test, ReleasingOneKeyDoesNotChangeOtherKeysOrMouseButtons)
{
    dispatch_now<input::key_press>(GLFW_KEY_A);
    dispatch_now<input::key_press>(GLFW_KEY_D);
    dispatch_now<input::mouse_input>(GLFW_MOUSE_BUTTON_LEFT, GLFW_PRESS);
    dispatch_now<input::process_input>();

    dispatch_now<input::key_release>(GLFW_KEY_A);

    EXPECT_TRUE(input::is_key_released(GLFW_KEY_A));
    EXPECT_TRUE(input::is_key_down(GLFW_KEY_D));
    EXPECT_FALSE(input::is_key_pressed(GLFW_KEY_D));
    EXPECT_TRUE(input::is_key_down(GLFW_MOUSE_BUTTON_LEFT));

    dispatch_now<polos::core::end_frame>();

    EXPECT_TRUE(input::is_key_down(GLFW_KEY_D));
    EXPECT_TRUE(input::is_key_down(GLFW_MOUSE_BUTTON_LEFT));
}

}// namespace
