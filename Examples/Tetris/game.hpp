///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef TETRIS_GAME_HPP
#define TETRIS_GAME_HPP

#include "tetro.hpp"

#include <glm/glm.hpp>

#include <array>
#include <random>

namespace tetris
{

class game
{
public:
    void setup(polos::scene::scene* t_scene);

    void update(float t_dt);
    void render(float t_dt) const;
private:
    static constexpr int32_t kGridH{19};
    static constexpr int32_t kGridW{12};
    static constexpr int32_t kHalfGridW{kGridW / 2};

    static constexpr glm::vec3 kStartPos{0.0F, kGridH - 1, -9.0F};
    static constexpr glm::vec3 kHintStartPos{9.0F, (kGridH / 2) + 1, -9.0F};

    static constexpr float kMoveInterval{1.0F};
    static constexpr float kFastMoveInterval{0.1F};

    struct board_cell
    {
        polos::ecs::entity_handle entity{polos::ecs::kInvalidEntityHandle};
    };

    auto create_piece_() -> tetromino;

    [[nodiscard]] auto can_place_(glm::vec2 t_center, std::array<glm::vec2, 4U> const& t_offsets) const -> bool;

    void move_background_(float t_dt);
    auto try_move_(tetromino& t_tetro, glm::vec2 t_delta) -> bool;
    void rotate_current_piece_();
    void handle_input_();
    void lock_current_piece_();
    void check_row_completion_();
    void restart_();

    static void update_piece_transforms_(tetromino& t_tetro);
    static auto to_board_cell_(glm::vec2 t_position) -> glm::ivec2;

    polos::scene::scene*      m_scene{nullptr};
    polos::ecs::entity_handle m_backdrop{polos::ecs::kInvalidEntityHandle};
    float                     m_backdrop_time{0.0F};

    std::array<std::array<board_cell, kGridW>, kGridH> m_board;

    std::array<piece_factory, 7U> m_piece_bag{
        &create_hero,
        &create_smashboy,
        &create_blue_ricky,
        &create_orange_ricky,
        &create_rhode_island_z,
        &create_teewee,
        &create_cleveland_z,
    };
    std::mt19937 m_generator{std::random_device{}()};
    std::size_t  m_next_piece{0U};

    tetromino m_current_tetro;
    bool      m_game_over{false};
    float     m_accumulated_time{0.0F};

    tetromino m_next_tetro;

    polos::ecs::entity_handle m_sky_light;
};

}// namespace tetris

#endif// TETRIS_GAME_HPP
