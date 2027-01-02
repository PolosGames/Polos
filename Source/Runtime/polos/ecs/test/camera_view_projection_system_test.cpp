#include "polos/ecs/systems/camera_view_projection_system.hpp"
#include "polos/scene/scene.hpp"

#include <gtest/gtest.h>

#include <memory>

namespace polos::ecs
{
namespace
{
class camera_view_projection_system_test : public ::testing::Test
{
protected:
    void SetUp() override
    {
        m_scene = std::make_unique<scene::scene>();
    }

    std::unique_ptr<scene::scene> m_scene;
    camera_view_projection_system m_system;
};

TEST_F(camera_view_projection_system_test, ComputesViewProjIntoRenderDataAndBumpsVersion)
{
    auto const camera = m_scene->active_camera;
    ASSERT_TRUE(scene::is_camera_valid(camera));
    EXPECT_EQ(m_scene->get_render_data().camera_version, 0U);

    m_system.update(m_scene.get(), 1280U, 720U);

    auto const& render_data = m_scene->get_render_data();
    EXPECT_EQ(render_data.camera_version, 1U);

    auto const* cam = m_scene->get_camera(camera);
    ASSERT_NE(cam, nullptr);

    // The camera's own world position should project to w == 0 in perspective clip space.
    auto const clip_at_camera = render_data.camera.view_proj * glm::vec4{cam->position, 1.0F};
    EXPECT_NEAR(clip_at_camera.w, 0.0F, 1.0e-5F);

    // A point in front of the camera (looking down -Z) should be inside all 6 frustum planes.
    glm::vec4 const point_in_front{0.0F, 0.0F, 0.0F, 1.0F};
    for (auto const& plane : render_data.camera.frustum_planes)
    {
        EXPECT_GT(glm::dot(plane, point_in_front), 0.0F);
    }
}

TEST_F(camera_view_projection_system_test, RecomputesOnlyWhenCameraExtentOrActiveCameraChanges)
{
    auto const camera = m_scene->active_camera;
    m_system.update(m_scene.get(), 1280U, 720U);
    m_scene->clear_dirty_entities();
    auto const initial_vp = m_scene->get_render_data().camera.view_proj;
    EXPECT_EQ(m_scene->get_render_data().camera_version, 1U);

    // Clean update is a no-op.
    m_system.update(m_scene.get(), 1280U, 720U);
    EXPECT_EQ(m_scene->get_render_data().camera_version, 1U);
    EXPECT_EQ(m_scene->get_render_data().camera.view_proj, initial_vp);

    // Position change updates view_proj and bumps camera_version.
    m_scene->get_mutable_camera(camera)->position = {3.0F, 4.0F, 10.0F};
    m_system.update(m_scene.get(), 1280U, 720U);
    m_scene->clear_dirty_entities();
    EXPECT_EQ(m_scene->get_render_data().camera_version, 2U);
    auto const moved_vp = m_scene->get_render_data().camera.view_proj;
    EXPECT_NE(moved_vp, initial_vp);
    auto const clip_at_moved = moved_vp * glm::vec4{3.0F, 4.0F, 10.0F, 1.0F};
    EXPECT_NEAR(clip_at_moved.w, 0.0F, 1.0e-5F);

    // Camera settings change updates projection.
    m_scene->get_mutable_camera(camera)->fov = 90.0F;
    m_system.update(m_scene.get(), 1280U, 720U);
    m_scene->clear_dirty_entities();
    EXPECT_EQ(m_scene->get_render_data().camera_version, 3U);
    auto const fov_vp = m_scene->get_render_data().camera.view_proj;
    EXPECT_NE(fov_vp, moved_vp);

    // Swapchain extent change updates projection.
    m_system.update(m_scene.get(), 800U, 800U);
    EXPECT_EQ(m_scene->get_render_data().camera_version, 4U);
    auto const resized_vp = m_scene->get_render_data().camera.view_proj;
    EXPECT_NE(resized_vp, fov_vp);

    // Switching active camera recomputes for the new camera.
    auto const other = m_scene->create_camera(scene::camera{
        .position = {-2.0F, 1.0F, 6.0F},
        .type     = scene::camera_type::kOrtho,
        .size     = 20.0F,
    });
    ASSERT_TRUE(m_scene->set_active_camera(other));
    m_system.update(m_scene.get(), 800U, 800U);
    EXPECT_EQ(m_scene->get_render_data().camera_version, 5U);
    auto const ortho_vp = m_scene->get_render_data().camera.view_proj;
    EXPECT_NE(ortho_vp, glm::mat4{1.0F});
    EXPECT_NE(ortho_vp, resized_vp);
}

TEST_F(camera_view_projection_system_test, HandlesNullZeroExtentAndRetiredCameras)
{
    m_system.update(nullptr, 1280U, 720U);
    m_system.update(m_scene.get(), 0U, 720U);
    m_system.update(m_scene.get(), 1280U, 0U);
    EXPECT_EQ(m_scene->get_render_data().camera_version, 0U);

    m_system.update(m_scene.get(), 1280U, 720U);
    EXPECT_EQ(m_scene->get_render_data().camera_version, 1U);

    ASSERT_TRUE(m_scene->retire_camera(m_scene->active_camera));
    m_system.update(m_scene.get(), 1280U, 720U);
    EXPECT_EQ(m_scene->get_render_data().camera_version, 1U);
}

}// namespace
}// namespace polos::ecs
