#include "polos/app/i_live_layer.hpp"
#include "polos/communication/event_bus.hpp"
#include "polos/core/engine.hpp"
#include "polos/core/events/end_frame.hpp"
#include "polos/core/events/engine_terminate.hpp"
#include "polos/core/events/engine_update.hpp"
#include "polos/ecs/components/camera_component.hpp"
#include "polos/ecs/components/editor_camera_controller_component.hpp"
#include "polos/ecs/components/mesh_renderer_component.hpp"
#include "polos/ecs/components/transform_component.hpp"
#include "polos/gui/backend.hpp"
#include "polos/input/events/key_press.hpp"
#include "polos/input/events/key_release.hpp"
#include "polos/input/events/mouse_input.hpp"
#include "polos/input/input_state.hpp"
#include "polos/platform/events/window_framebuffer_resize.hpp"
#include "polos/platform/platform_manager.hpp"
#include "polos/rendering/cache/mesh_cache.hpp"
#include "polos/rendering/common.hpp"
#include "polos/rendering/events/render_update.hpp"
#include "polos/scene/scene.hpp"
#include "polos/scene/scene_manager.hpp"

#include <gtest/gtest.h>
#include <imgui.h>

#include <GLFW/glfw3.h>

#include <cstdlib>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace polos::core
{
namespace
{
constexpr unsigned kFrameCount{5U};

struct smoke_state
{
    unsigned                      updates{0U};
    unsigned                      render_updates{0U};
    unsigned                      completed_frames{0U};
    unsigned                      gui_frames{0U};
    bool                          window_created{false};
    bool                          camera_moved{false};
    bool                          cursor_captured{false};
    bool                          cursor_released{false};
    std::vector<std::string_view> lifecycle;
};

class smoke_application final : public app::i_live_layer
{
public:
    explicit smoke_application(smoke_state& t_state)
        : m_state{t_state}
    {}

    ~smoke_application() override
    {
        m_state.lifecycle.push_back("destruct");
    }

    auto name() const -> char const* override
    {
        return "EngineIntegrationTest";
    }

    auto create() -> void override
    {
        m_state.lifecycle.push_back("create");
        auto&      platform    = platform::platform_manager::get();
        auto const framebuffer = platform.get_window_surface().get_framebuffer_size();
        m_state.window_created = platform.get_main_window() != nullptr && framebuffer.width > 0 && framebuffer.height > 0;

        auto& meshes = rendering::mesh_cache::get();
        EXPECT_EQ(meshes.get_mesh_count(), 0U);
        rendering::mesh_primitive_data const mesh{
            .name = "mesh.SmokeTriangle",
            .primitive_vertices =
                {
                    {.position = {-0.5F, -0.5F, 0.0F}},
                    {.position = {0.5F, -0.5F, 0.0F}},
                    {.position = {0.0F, 0.5F, 0.0F}},
                },
            .primitive_indices = {0U, 1U, 2U},
        };
        auto const mesh_id    = meshes.add_mesh("mesh.SmokeTriangle"_sid, mesh);
        auto const mesh_index = meshes.get_mesh_index(mesh_id);

        auto*      scene            = scene::scene_manager::get().create_scene("Scene", true);
        auto const camera           = scene->active_camera;
        auto*      camera_transform = scene->get_mutable_component<ecs::transform_component>(camera);
        auto const triangle         = scene->new_entity(scene->scene_root, "SmokeTriangle"_sid);

        if (camera_transform == nullptr || !scene->has_component(camera, ecs::camera_component::kType) ||
            !scene->has_component(camera, ecs::editor_camera_controller_component::kType) || mesh_index == rendering::kInvalidMeshId ||
            scene->add_component(triangle, ecs::transform_component{}) == nullptr ||
            scene->add_component(triangle, ecs::mesh_renderer_component{.mesh_id = mesh_id}) == nullptr)
        {
            throw std::runtime_error{"Could not create the integration-test scene"};
        }
        camera_transform->position = {0.0F, 0.0F, 2.0F};

        communication::subscribe<engine_update>([&state = m_state, scene, triangle, mesh_id](engine_update&) {
            ++state.updates;
            if (state.updates == 1U)
            {
                communication::dispatch_now<input::mouse_input>(GLFW_MOUSE_BUTTON_RIGHT, GLFW_PRESS);
                communication::dispatch_now<input::key_press>(GLFW_KEY_W);
                communication::dispatch_defer<input::key_press>(GLFW_KEY_RIGHT);
                communication::dispatch_defer<input::key_release>(GLFW_KEY_RIGHT);
            }
            if (state.updates == 2U)
            {
                EXPECT_TRUE(input::is_key_pressed(GLFW_KEY_RIGHT));
                EXPECT_TRUE(input::is_key_released(GLFW_KEY_RIGHT));
                EXPECT_FALSE(input::is_key_down(GLFW_KEY_RIGHT));
            }
            if (state.completed_frames == 1U && scene->has_component(triangle, ecs::component_type::kMeshRenderer))
            {
                EXPECT_TRUE(scene->remove_component(triangle, ecs::component_type::kMeshRenderer));
            }
            if (state.completed_frames == 2U && !scene->has_component(triangle, ecs::component_type::kMeshRenderer))
            {
                EXPECT_NE(scene->add_component(triangle, ecs::mesh_renderer_component{.mesh_id = mesh_id}), nullptr);
            }
            if (state.updates == 3U)
            {
                communication::dispatch_now<input::mouse_input>(GLFW_MOUSE_BUTTON_RIGHT, GLFW_RELEASE);
                communication::dispatch_now<input::key_release>(GLFW_KEY_W);
            }
            if (state.updates >= 120U)
            {
                communication::dispatch_now<engine_terminate>();
            }
        });
        communication::subscribe<rendering::render_update>([&state = m_state, scene, triangle, mesh_index, camera_transform](rendering::render_update&) {
            auto const expected_mesh = state.completed_frames == 1U ? rendering::kInvalidMeshId : mesh_index;
            EXPECT_EQ(scene->get_render_data().mesh_instances[triangle.index].mesh_id, expected_mesh) << "Frame " << state.completed_frames;
            auto const* active_camera = scene->get_component<ecs::camera_component>(scene->active_camera);
            ASSERT_NE(active_camera, nullptr);
            auto const clip_at_camera = active_camera->view_proj * glm::vec4{camera_transform->position, 1.0F};
            EXPECT_NEAR(clip_at_camera.w, 0.0F, 1.0e-5F);
            ++state.render_updates;
            state.lifecycle.push_back("render");
            state.camera_moved     = state.camera_moved || camera_transform->position.z < 2.0F;
            auto const cursor_mode = glfwGetInputMode(platform::platform_manager::get().get_main_window(), GLFW_CURSOR);
            state.cursor_captured  = state.cursor_captured || cursor_mode == GLFW_CURSOR_DISABLED;
            state.cursor_released  = state.cursor_released || (state.cursor_captured && cursor_mode == GLFW_CURSOR_NORMAL);

            ImGui::SetNextWindowSize({320.0F, 180.0F});
            if (ImGui::Begin("Integration GUI"))
            {
                ImGui::TextUnformatted("A scene and a GUI overlay.");
                auto const texture = gui::backend::get_image_texture(rendering::kDefaultTexture);
                EXPECT_NE(texture, 0U);
                ImGui::Image(texture, {24.0F, 24.0F});
                float values[]{0.0F, 0.0F, 0.0F};
                ImGui::DragFloat2("Two values", values);
                ImGui::DragFloat3("Three values", values);
                ++state.gui_frames;
            }
            ImGui::End();
        });
        communication::subscribe<end_frame>([&state = m_state](end_frame&) {
            ++state.completed_frames;
            state.lifecycle.push_back("end-frame");
            if (state.completed_frames == 1U)
            {
                // Exercise swapchain recreation before checking the remaining frames.
                int width{};
                int height{};
                glfwGetFramebufferSize(platform::platform_manager::get().get_main_window(), &width, &height);
                communication::dispatch_now<platform::window_framebuffer_resize>(width, height);
            }
            if (state.completed_frames == kFrameCount)
            {
                communication::dispatch_now<engine_terminate>();
            }
        });
    }

    auto destroy() -> void override
    {
        m_state.lifecycle.push_back("destroy");
    }
private:
    smoke_state& m_state;
};

TEST(EngineIntegrationTest, RendersSceneAndGuiAcrossFrameSlots)
{
#if defined(__linux__)
    if (std::getenv("DISPLAY") == nullptr && std::getenv("WAYLAND_DISPLAY") == nullptr)
    {
        GTEST_SKIP() << "A window-system display is required for this integration test";
    }
#endif

    smoke_state state;

    auto const result = engine::run(new smoke_application{state});

    EXPECT_EQ(result, 0);
    EXPECT_TRUE(state.window_created);
    EXPECT_TRUE(state.camera_moved);
    EXPECT_TRUE(state.cursor_captured);
    EXPECT_TRUE(state.cursor_released);
    EXPECT_GE(state.updates, 1U);
    EXPECT_EQ(state.render_updates, kFrameCount);
    EXPECT_EQ(state.completed_frames, kFrameCount);
    EXPECT_EQ(state.gui_frames, kFrameCount);
    std::vector<std::string_view> expected_lifecycle{"create"};
    for (unsigned frame = 0U; frame < kFrameCount; ++frame)
    {
        expected_lifecycle.insert(expected_lifecycle.end(), {"render", "end-frame"});
    }
    expected_lifecycle.insert(expected_lifecycle.end(), {"destroy", "destruct"});
    EXPECT_EQ(state.lifecycle, expected_lifecycle);
}

}// namespace
}// namespace polos::core
