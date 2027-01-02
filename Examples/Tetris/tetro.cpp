///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "tetro.hpp"

#include "polos/scene/scene_util.hpp"

#include <string>

namespace tetris
{
using namespace polos;

auto create_hero(glm::vec2 const t_spawn) -> tetromino_definition
{
    static constexpr std::array<glm::vec2, 4U> kPieceLocalPos{
        glm::vec2{-1.5F, 0.5F},
        glm::vec2{-0.5F, 0.5F},
        glm::vec2{0.5F, 0.5F},
        glm::vec2{1.5F, 0.5F},
    };
    auto const center = t_spawn - glm::vec2{0.5F, 0.5F};
    return {.type = piece_type::kHero, .center = center, .offsets = kPieceLocalPos, .material = "material.Hero"_sid, .name = "Hero"};
}

auto create_smashboy(glm::vec2 const t_spawn) -> tetromino_definition
{
    static constexpr std::array<glm::vec2, 4U> kPieceLocalPos{
        glm::vec2{-0.5F, 0.5F},
        glm::vec2{0.5F, 0.5F},
        glm::vec2{-0.5F, -0.5F},
        glm::vec2{0.5F, -0.5F},
    };
    auto const center = t_spawn - glm::vec2{0.5F, 0.5F};
    return {.type = piece_type::kSmashboy, .center = center, .offsets = kPieceLocalPos, .material = "material.Smashboy"_sid, .name = "Smashboy"};
}

auto create_blue_ricky(glm::vec2 const t_spawn) -> tetromino_definition
{
    static constexpr std::array<glm::vec2, 4U> kPieceLocalPos{
        glm::vec2{-1.0F, 1.0F},
        glm::vec2{-1.0F, 0.0F},
        glm::vec2{0.0F, 0.0F},
        glm::vec2{1.0F, 0.0F},
    };
    auto const center = t_spawn - glm::vec2{0.0F, 1.0F};
    return {.type = piece_type::kBlueRicky, .center = center, .offsets = kPieceLocalPos, .material = "material.BlueRicky"_sid, .name = "BlueRicky"};
}

auto create_orange_ricky(glm::vec2 const t_spawn) -> tetromino_definition
{
    static constexpr std::array<glm::vec2, 4U> kPieceLocalPos{
        glm::vec2{1.0F, 1.0F},
        glm::vec2{-1.0F, 0.0F},
        glm::vec2{0.0F, 0.0F},
        glm::vec2{1.0F, 0.0F},
    };
    auto const center = t_spawn - glm::vec2{0.0F, 1.0F};
    return {.type = piece_type::kOrangeRicky, .center = center, .offsets = kPieceLocalPos, .material = "material.OrangeRicky"_sid, .name = "OrangeRicky"};
}

auto create_rhode_island_z(glm::vec2 const t_spawn) -> tetromino_definition
{
    static constexpr std::array<glm::vec2, 4U> kPieceLocalPos{
        glm::vec2{-1.0F, 1.0F},
        glm::vec2{0.0F, 1.0F},
        glm::vec2{0.0F, 0.0F},
        glm::vec2{1.0F, 0.0F},
    };
    auto const center = t_spawn - glm::vec2{0.0F, 1.0F};
    return {.type = piece_type::kRhodeIslandZ, .center = center, .offsets = kPieceLocalPos, .material = "material.RhodeIslandZ"_sid, .name = "RhodeIslandZ"};
}

auto create_teewee(glm::vec2 const t_spawn) -> tetromino_definition
{
    static constexpr std::array<glm::vec2, 4U> kPieceLocalPos{
        glm::vec2{0.0F, 1.0F},
        glm::vec2{-1.0F, 0.0F},
        glm::vec2{0.0F, 0.0F},
        glm::vec2{1.0F, 0.0F},
    };
    auto const center = t_spawn - glm::vec2{0.0F, 1.0F};
    return {.type = piece_type::kTeewee, .center = center, .offsets = kPieceLocalPos, .material = "material.Teewee"_sid, .name = "Teewee"};
}

auto create_cleveland_z(glm::vec2 const t_spawn) -> tetromino_definition
{
    static constexpr std::array<glm::vec2, 4U> kPieceLocalPos{
        glm::vec2{0.0F, 1.0F},
        glm::vec2{1.0F, 1.0F},
        glm::vec2{-1.0F, 0.0F},
        glm::vec2{0.0F, 0.0F},
    };
    auto const center = t_spawn - glm::vec2{0.0F, 1.0F};
    return {.type = piece_type::kClevelandZ, .center = center, .offsets = kPieceLocalPos, .material = "material.ClevelandZ"_sid, .name = "ClevelandZ"};
}

auto create_tetromino(tetromino_definition const& t_piece, float const t_z_pos) -> tetromino
{
    tetromino tetro{.type = t_piece.type, .center = t_piece.center, .offsets = t_piece.offsets};
    for (std::size_t i{0}; i < t_piece.offsets.size(); ++i)
    {
        auto const position = glm::vec3{t_piece.center + t_piece.offsets[i], t_z_pos};
        tetro.entities[i]   = scene::create_textured_cuboid(
            scene::cuboid_details{
                .name     = std::string{t_piece.name} + std::to_string(i),
                .position = position,
                .material = t_piece.material,
            });
    }

    return tetro;
}

}// namespace tetris
