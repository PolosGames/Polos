///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "game.hpp"

#include "polos/input/input_state.hpp"

#include <imgui.h>
#include <polos/scene/scene.hpp>
#include <polos/scene/scene_util.hpp>

#include <GLFW/glfw3.h>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace tetris
{
using namespace polos;

namespace
{

constexpr glm::vec3 kBackdropCenter{0.0F, 10.0F, -10.0F};
constexpr float     kBackdropScale{96.0F};
constexpr float     kBackdropPeriod{24.0F};

}// namespace

void game::setup(polos::scene::scene* t_scene)
{
    m_scene = t_scene;

    m_sky_light = scene::create_sky_light(
        scene::sky_light_details{
            .color           = glm::vec3{1.0F},
            .ambient_factor  = 0.8F,
            .specular_factor = 0.5F,
        });

    auto const camera = scene::create_camera(
        scene::camera_details{
            .name        = "Camera",
            .position    = {0.0F, 10.F, 10.F},
            .camera_type = polos::ecs::camera_type::kPerspective,
            .near_z      = 1.0F,
            .far_z       = 30.0F,
            // .size       = 32.0F,
        });
    m_scene->active_camera = camera;

    constexpr auto kBackdropMat = "material.Aurora_Backdrop"_sid;
    constexpr auto kBorderMat   = "material.GridBorder"_sid;

    m_backdrop = scene::create_textured_quad(
        scene::quad_details{
            .name     = "Background",
            .position = kBackdropCenter,
            .scale    = kBackdropScale,
            .material = kBackdropMat,
        });
    m_backdrop_time = 0.0F;

    // Border
    for (uint32_t row{kGridH - 1}; row > 0; --row)
    {
        m_board[row][0U].entity = scene::create_textured_cuboid(
            scene::cuboid_details{
                .name     = "LeftBorder",
                .position = {-kHalfGridW, static_cast<float>(row), -9.0F},
                .material = kBorderMat,
            });
        m_board[row][kGridW - 1].entity = scene::create_textured_cuboid(
            scene::cuboid_details{
                .name     = "RightBorder",
                .position = {kHalfGridW - 1, static_cast<float>(row), -9.0F},
                .material = kBorderMat,
            });
    }
    for (int32_t col{0}; col < kGridW; ++col)
    {
        m_board[0U][static_cast<uint32_t>(col)].entity = scene::create_textured_cuboid(
            scene::cuboid_details{
                .name     = "BottomBorder",
                .position = {static_cast<float>(col) - static_cast<float>(kHalfGridW), 0.0F, -9.0F},
                .material = kBorderMat,
            });
    }

    scene::create_textured_quad(
        scene::quad_details{
            .name          = "Tetris Grid",
            .dimensions    = {static_cast<float>(kGridW - 2), static_cast<float>(kGridH - 1)},
            .position      = {-0.5F, static_cast<float>(kGridH) / 2.0F, -9.5F},
            .material      = "material.GridCell"_sid,
            .tiling_factor = {static_cast<float>(kGridW - 2), static_cast<float>(kGridH - 1)},
        });

    restart_();
}

void game::update(float const t_dt)
{
    move_background_(t_dt);
    if (m_game_over)
    {
        if (input::is_key_pressed(GLFW_KEY_R))
        {
            restart_();
        }
        return;
    }

    handle_input_();

    m_accumulated_time += t_dt;
    auto const interval = input::is_key_down(GLFW_KEY_DOWN) ? kFastMoveInterval : kMoveInterval;
    if (m_accumulated_time >= interval)
    {
        m_accumulated_time = 0.0F;
        if (!try_move_(m_current_tetro, {0.0F, -1.0F}))
        {
            lock_current_piece_();
        }
    }
}

void game::render(float /*t_dt*/) const
{
    if (m_game_over)
    {
        constexpr auto kGameOverFlags = static_cast<ImGuiWindowFlags>(
            static_cast<unsigned int>(ImGuiWindowFlags_NoTitleBar) | static_cast<unsigned int>(ImGuiWindowFlags_AlwaysAutoResize) |
            static_cast<unsigned int>(ImGuiWindowFlags_NoSavedSettings) | static_cast<unsigned int>(ImGuiWindowFlags_NoMove));
        ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Always, {0.5F, 0.5F});
        if (ImGui::Begin("Game Over", nullptr, kGameOverFlags))
        {
            float const old_size = ImGui::GetFont()->Scale;
            ImGui::GetFont()->Scale *= 2;
            ImGui::PushFont(ImGui::GetFont());

            ImGui::TextUnformatted("Game Over");
            ImGui::TextUnformatted("Press R to restart");

            ImGui::GetFont()->Scale = old_size;
            ImGui::PopFont();
        }
        ImGui::End();
    }
}

auto game::create_piece_() -> tetromino
{
    if (m_next_piece == m_piece_bag.size())
    {
        std::ranges::shuffle(m_piece_bag, m_generator);
        m_next_piece = 0U;
    }

    auto const piece = m_piece_bag[m_next_piece++](glm::vec2{kHintStartPos});

    tetromino current_tet = m_next_tetro;

    if (!try_move_(current_tet, glm::vec2(kStartPos - kHintStartPos)))
    {
        m_game_over = true;
        return {};
    }

    m_next_tetro = create_tetromino(piece, kHintStartPos.z);

    return current_tet;
}

auto game::to_board_cell_(glm::vec2 t_position) -> glm::ivec2
{
    return glm::ivec2{t_position} + glm::ivec2{kHalfGridW, 0};
}

void game::move_background_(float const t_dt)
{
    m_backdrop_time          = std::fmod(m_backdrop_time + t_dt, kBackdropPeriod);
    float const phase        = (2.0F * std::numbers::pi_v<float> / kBackdropPeriod) * m_backdrop_time;
    auto*       bg_transform = scene::get_component_transform(m_backdrop);
    bg_transform->position   = kBackdropCenter + glm::vec3{2.6F * std::sin(phase), 1.4F * std::cos(phase), 0.0F};
}

auto game::can_place_(glm::vec2 t_center, std::array<glm::vec2, 4U> const& t_offsets) const -> bool
{
    return std::ranges::all_of(t_offsets, [&](glm::vec2 t_offset) {
        auto const cell = to_board_cell_(t_center + t_offset);
        auto const row  = static_cast<std::size_t>(cell.y);
        auto const col  = static_cast<std::size_t>(cell.x);
        return cell.x >= 0 && cell.x < kGridW && cell.y >= 0 && cell.y < kGridH && m_board[row][col].entity == ecs::kInvalidEntityHandle;
    });
}

auto game::try_move_(tetromino& t_tetro, glm::vec2 t_delta) -> bool
{
    auto const center = t_tetro.center + t_delta;
    if (!can_place_(center, t_tetro.offsets))
    {
        return false;
    }

    t_tetro.center = center;
    update_piece_transforms_(t_tetro);
    return true;
}

void game::rotate_current_piece_()
{
    if (m_current_tetro.type == piece_type::kSmashboy)
    {
        return;
    }

    auto offsets = m_current_tetro.offsets;
    for (auto& offset : offsets)
    {
        offset = {offset.y, -offset.x};
    }

    constexpr std::array kKicks{
        glm::vec2{0, 0},
        glm::vec2{-1, 0},
        glm::vec2{1, 0},
        glm::vec2{-2, 0},
        glm::vec2{2, 0},
        glm::vec2{0, 1},
        glm::vec2{0, -1},
        glm::vec2{0, 2},
        glm::vec2{0, -2},
    };
    for (auto const kick : kKicks)
    {
        auto const center = m_current_tetro.center + kick;
        if (can_place_(center, offsets))
        {
            m_current_tetro.center  = center;
            m_current_tetro.offsets = offsets;
            update_piece_transforms_(m_current_tetro);
            return;
        }
    }
}

void game::handle_input_()
{
    if (input::is_key_pressed(GLFW_KEY_UP))
    {
        rotate_current_piece_();
    }
    if (input::is_key_pressed(GLFW_KEY_RIGHT))
    {
        try_move_(m_current_tetro, {1.0F, 0.0F});
    }
    else if (input::is_key_pressed(GLFW_KEY_LEFT))
    {
        try_move_(m_current_tetro, {-1.0F, 0.0F});
    }
}

void game::update_piece_transforms_(tetromino& t_tetro)
{
    for (std::size_t i{0}; i < t_tetro.entities.size(); ++i)
    {
        scene::get_component_transform(t_tetro.entities[i])->position = glm::vec3{t_tetro.center + t_tetro.offsets[i], kStartPos.z};
    }
}

void game::lock_current_piece_()
{
    for (std::size_t i{0}; i < m_current_tetro.entities.size(); ++i)
    {
        auto const cell = to_board_cell_(m_current_tetro.center + m_current_tetro.offsets[i]);
        auto const row  = static_cast<std::size_t>(cell.y);
        auto const col  = static_cast<std::size_t>(cell.x);

        m_board[row][col].entity = m_current_tetro.entities[i];
    }

    check_row_completion_();
    m_current_tetro = create_piece_();
}

void game::check_row_completion_()
{
    size_t write_row{1U};
    for (size_t read_row{1U}; read_row < kGridH; ++read_row)
    {
        auto&      row  = m_board[read_row];
        bool const full = std::all_of(row.begin() + 1, row.end() - 1, [](board_cell const& t_cell) {
            return t_cell.entity != ecs::kInvalidEntityHandle;
        });

        if (full)
        {
            for (size_t col{1U}; col < kGridW - 1; ++col)
            {
                scene::retire_entity(row[col].entity);
                row[col] = {};
            }
            continue;
        }

        if (write_row != read_row)
        {
            auto const drop = static_cast<float>(read_row - write_row);
            for (size_t col{1U}; col < kGridW - 1; ++col)
            {
                auto& cell = row[col];
                if (cell.entity != ecs::kInvalidEntityHandle)
                {
                    scene::get_component_transform(cell.entity)->position.y -= drop;
                }
                m_board[write_row][col] = cell;
                cell                    = {};
            }
        }

        ++write_row;
    }
}

void game::restart_()
{
    for (std::size_t row{1U}; row < kGridH; ++row)
    {
        for (std::size_t col{1U}; col < kGridW - 1; ++col)
        {
            auto& cell = m_board[row][col];
            if (cell.entity != ecs::kInvalidEntityHandle)
            {
                scene::retire_entity(cell.entity);
                cell = {};
            }
        }
    }

    for (auto const& piece : m_next_tetro.entities)
    {
        scene::retire_entity(piece);
    }
    m_next_tetro = {};

    m_game_over        = false;
    m_accumulated_time = 0.0F;

    std::ranges::shuffle(m_piece_bag, m_generator);
    std::iter_swap(m_piece_bag.begin(), std::ranges::find(m_piece_bag, &create_hero));
    m_next_piece    = 0U;
    m_next_tetro    = create_tetromino(m_piece_bag[m_next_piece++](glm::vec2{kHintStartPos}), kHintStartPos.z);
    m_current_tetro = create_piece_();
}

}// namespace tetris
