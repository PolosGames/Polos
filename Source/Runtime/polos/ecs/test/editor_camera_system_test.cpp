#include "polos/ecs/components/camera_component.hpp"
#include "polos/ecs/components/editor_camera_controller_component.hpp"
#include "polos/ecs/components/transform_component.hpp"
#include "polos/ecs/systems/editor_camera_system.hpp"
#include "polos/input/input_state.hpp"
#include "polos/scene/scene.hpp"

#include <gtest/gtest.h>

#include <GLFW/glfw3.h>

#include <array>
#include <cmath>
#include <memory>

namespace polos::ecs
{
namespace
{
class editor_camera_system_test : public ::testing::Test
{
protected:
    void SetUp() override
    {
        input::g_input_state = {};
        m_scene              = std::make_unique<scene::scene>();
        m_transform          = m_scene->get_mutable_component<transform_component>(m_scene->active_camera);
    }

    void TearDown() override
    {
        input::g_input_state = {};
    }

    static auto hold_(int t_key) -> void
    {
        input::g_input_state.keys_down.set(static_cast<std::size_t>(t_key));
    }

    std::unique_ptr<scene::scene> m_scene;
    transform_component*          m_transform{};
    editor_camera_system          m_system;
};

TEST_F(editor_camera_system_test, MovementRequiresRightMouseAndSmoothlyStopsOnRelease)
{
    auto const start = m_transform->position;
    hold_(GLFW_KEY_W);
    m_system.update(m_scene.get(), 0.05F);
    EXPECT_EQ(m_transform->position, start);

    hold_(GLFW_MOUSE_BUTTON_RIGHT);
    m_system.update(m_scene.get(), 0.05F);
    auto const moving_position = m_transform->position;
    auto const first_distance  = start.z - moving_position.z;
    EXPECT_GT(first_distance, 0.0F);
    EXPECT_LT(first_distance, 5.0F * 0.05F);

    input::g_input_state.keys_down.reset(GLFW_MOUSE_BUTTON_RIGHT);
    m_system.update(m_scene.get(), 0.05F);
    auto const stopping_distance = moving_position.z - m_transform->position.z;
    EXPECT_GT(stopping_distance, 0.0F);
    EXPECT_LT(stopping_distance, first_distance);
    for (int i{0}; i < 30; ++i)
    {
        m_system.update(m_scene.get(), 0.05F);
    }
    auto const stopped_position = m_transform->position;
    m_system.update(m_scene.get(), 0.05F);
    EXPECT_EQ(m_transform->position, stopped_position);
}

TEST_F(editor_camera_system_test, MovementUsesCameraHeadingWorldVerticalAndNormalizedDiagonals)
{
    struct movement
    {
        std::array<int, 3> keys;
        float              yaw;
        glm::vec3          direction;
    };
    std::array const movements{
        movement{{GLFW_KEY_W, -1, -1}, 0.0F, {0.0F, 0.0F, -1.0F}},
        movement{{GLFW_KEY_S, -1, -1}, 0.0F, {0.0F, 0.0F, 1.0F}},
        movement{{GLFW_KEY_A, -1, -1}, 0.0F, {-1.0F, 0.0F, 0.0F}},
        movement{{GLFW_KEY_D, -1, -1}, 0.0F, {1.0F, 0.0F, 0.0F}},
        movement{{GLFW_KEY_SPACE, -1, -1}, 90.0F, {0.0F, 1.0F, 0.0F}},
        movement{{GLFW_KEY_LEFT_CONTROL, -1, -1}, 90.0F, {0.0F, -1.0F, 0.0F}},
        movement{{GLFW_KEY_W, -1, -1}, 90.0F, {-1.0F, 0.0F, 0.0F}},
        movement{{GLFW_KEY_W, GLFW_KEY_D, GLFW_KEY_SPACE}, 0.0F, glm::normalize(glm::vec3{1.0F, 1.0F, -1.0F})},
    };
    float distance{0.0F};
    for (auto const& movement : movements)
    {
        m_system.update(nullptr, 0.0F);
        input::g_input_state  = {};
        m_transform->position = glm::vec3{0.0F};
        m_transform->rotation = {0.0F, movement.yaw, 0.0F};
        hold_(GLFW_MOUSE_BUTTON_RIGHT);
        for (auto key : movement.keys)
        {
            if (key >= 0)
            {
                hold_(key);
            }
        }
        m_system.update(m_scene.get(), 0.1F);
        auto const actual_distance = glm::length(m_transform->position);
        ASSERT_GT(actual_distance, 0.0F);
        EXPECT_LT(glm::length(m_transform->position / actual_distance - movement.direction), 0.0001F);
        if (distance == 0.0F)
        {
            distance = actual_distance;
        }
        EXPECT_NEAR(actual_distance, distance, 0.0001F);
    }
}

TEST_F(editor_camera_system_test, MouseLookIgnoresCaptureDeltaClampsPitchAndWrapsYawSmoothly)
{
    m_transform->rotation            = {0.0F, 179.0F, 0.0F};
    input::g_input_state.mouse_delta = {1000.0F, 1000.0F};
    hold_(GLFW_MOUSE_BUTTON_RIGHT);
    m_system.update(m_scene.get(), 0.1F);
    EXPECT_EQ(m_transform->rotation, (glm::vec3{0.0F, 179.0F, 0.0F}));

    input::g_input_state.mouse_delta = {-40.0F, -10000.0F};
    m_system.update(m_scene.get(), 0.1F);
    auto const yaw_change = std::remainder(m_transform->rotation.y - 179.0F, 360.0F);
    EXPECT_GT(yaw_change, 0.0F);
    EXPECT_LT(yaw_change, 4.0F);
    EXPECT_GT(m_transform->rotation.x, 0.0F);
    EXPECT_LT(m_transform->rotation.x, 89.9F);

    input::g_input_state.mouse_delta = glm::vec2{0.0F};
    for (int i{0}; i < 20; ++i)
    {
        m_system.update(m_scene.get(), 0.1F);
    }
    EXPECT_NEAR(m_transform->rotation.x, 89.9F, 0.001F);
    EXPECT_NEAR(m_transform->rotation.y, -177.0F, 0.001F);
}

TEST_F(editor_camera_system_test, CameraAndSceneChangesDiscardMomentumAndUseTheNewRotation)
{
    hold_(GLFW_MOUSE_BUTTON_RIGHT);
    hold_(GLFW_KEY_W);
    m_system.update(m_scene.get(), 0.1F);

    auto const other_camera = m_scene->new_entity();
    m_scene->add_component(other_camera, camera_component{});
    m_scene->add_component(other_camera, editor_camera_controller_component{});
    auto* other_transform = m_scene->add_component(other_camera, transform_component{.position = {1.0F, 2.0F, 3.0F}, .rotation = {20.0F, 30.0F, 0.0F}});
    ASSERT_TRUE(m_scene->set_active_camera(other_camera));
    input::g_input_state = {};
    m_system.update(m_scene.get(), 0.1F);
    EXPECT_EQ(other_transform->position, (glm::vec3{1.0F, 2.0F, 3.0F}));
    EXPECT_EQ(other_transform->rotation, (glm::vec3{20.0F, 30.0F, 0.0F}));

    auto other_scene = std::make_unique<scene::scene>();
    m_system.update(other_scene.get(), 0.1F);
    EXPECT_EQ(other_scene->get_component<transform_component>(other_scene->active_camera)->position, (glm::vec3{0.0F, 0.0F, 5.0F}));
}

TEST_F(editor_camera_system_test, SkipsNonEditorCamerasAndMissingOrRetiredCameras)
{
    hold_(GLFW_MOUSE_BUTTON_RIGHT);
    hold_(GLFW_KEY_W);
    auto const camera = m_scene->active_camera;
    auto const start  = m_transform->position;
    ASSERT_TRUE(m_scene->remove_component(camera, component_type::kEditorCameraController));
    m_system.update(m_scene.get(), 0.1F);
    EXPECT_EQ(m_transform->position, start);

    m_scene->add_component(camera, editor_camera_controller_component{});
    ASSERT_TRUE(m_scene->remove_component(camera, component_type::kTransform));
    m_system.update(m_scene.get(), 0.1F);
    ASSERT_TRUE(m_scene->retire_entity(camera));
    m_system.update(m_scene.get(), 0.1F);
    m_system.update(nullptr, 0.1F);
    EXPECT_TRUE(m_scene->active_camera == kInvalidEntityHandle);
}

}// namespace
}// namespace polos::ecs
