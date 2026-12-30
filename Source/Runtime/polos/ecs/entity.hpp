///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_ECS_ENTITY_HPP
#define POLOS_ECS_ENTITY_HPP

#include "polos/ecs/component.hpp"
#include "polos/ecs/settings.hpp"
#include "polos/polos_api.hpp"

#include <array>
#include <bitset>
#include <cstdint>
#include <limits>
#include <vector>

namespace polos::ecs
{

using entity_index   = std::uint32_t;
using entity_version = std::uint32_t;

struct entity_handle
{
    entity_index   index;
    entity_version version;
};

inline constexpr entity_index  kInvalidEntityIndex{settings::kMaxEntities};
inline constexpr entity_index  kInvalidEntityVersion{std::numeric_limits<std::uint32_t>::max()};
inline constexpr entity_handle kInvalidEntityHandle{
    .index   = kInvalidEntityIndex,
    .version = kInvalidEntityVersion,
};

auto POLOS_API is_entity_valid(entity_handle t_handle) -> bool;

struct entity_data
{
    entity_handle               handle;
    std::bitset<kMaxComponents> component_mask;
};

using entity       = entity_data;
using dirty_entity = entity_data;

struct serialized_entity
{
    std::uint8_t                              component_count{0U};
    std::uint32_t                             component_types{0U};
    std::array<std::uint32_t, kMaxComponents> component_indices;
};

}// namespace polos::ecs

auto operator<<(std::vector<polos::ecs::serialized_entity>& t_entities, polos::ecs::entity const& t_entity) -> std::vector<polos::ecs::serialized_entity>&;

inline constexpr auto operator==(polos::ecs::entity_handle const& t_lhs, polos::ecs::entity_handle const& t_rhs) -> bool
{
    return t_lhs.index == t_rhs.index && t_lhs.version == t_rhs.version;
}

inline constexpr auto operator!=(polos::ecs::entity_handle const& t_lhs, polos::ecs::entity_handle const& t_rhs) -> bool
{
    return !operator==(t_lhs, t_rhs);
}

#endif// POLOS_ECS_ENTITY_HPP
