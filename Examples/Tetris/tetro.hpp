///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef TETRIS_TETRO_HPP
#define TETRIS_TETRO_HPP

#include "polos/ecs/entity.hpp"
#include "polos/rendering/common.hpp"

#include <glm/glm.hpp>

#include <array>
#include <cstdint>
#include <string_view>

namespace polos::scene
{
class scene;
}// namespace polos::scene

namespace tetris
{

enum class piece_type : std::uint8_t
{
    kHero,
    kSmashboy,
    kBlueRicky,
    kOrangeRicky,
    kRhodeIslandZ,
    kTeewee,
    kClevelandZ,
};

struct tetromino
{
    piece_type                                type{piece_type::kHero};
    glm::vec2                                 center{0.0F};
    std::array<glm::vec2, 4U>                 offsets{};
    std::array<polos::ecs::entity_handle, 4U> entities{};
};

struct tetromino_definition
{
    piece_type                    type;
    glm::vec2                     center;
    std::array<glm::vec2, 4U>     offsets;
    polos::rendering::resource_id material;
    std::string_view              name;
};

using piece_factory = tetromino_definition (*)(glm::vec2);

auto create_hero(glm::vec2 t_spawn) -> tetromino_definition;
auto create_smashboy(glm::vec2 t_spawn) -> tetromino_definition;
auto create_blue_ricky(glm::vec2 t_spawn) -> tetromino_definition;
auto create_orange_ricky(glm::vec2 t_spawn) -> tetromino_definition;
auto create_rhode_island_z(glm::vec2 t_spawn) -> tetromino_definition;
auto create_teewee(glm::vec2 t_spawn) -> tetromino_definition;
auto create_cleveland_z(glm::vec2 t_spawn) -> tetromino_definition;

auto create_tetromino(tetromino_definition const& t_piece, float t_z_pos) -> tetromino;

}// namespace tetris

#endif// TETRIS_TETRO_HPP
