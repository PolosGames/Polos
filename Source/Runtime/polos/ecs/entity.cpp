///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/ecs/entity.hpp"

#include "polos/ecs/settings.hpp"

namespace polos::ecs
{
auto is_entity_valid(entity_handle t_handle) -> bool
{
    return t_handle.index < kInvalidEntityIndex && t_handle.version < kInvalidEntityVersion;
}

}// namespace polos::ecs

auto operator<<(std::vector<polos::ecs::serialized_entity>& t_entities, polos::ecs::entity_data const& t_entity) -> std::vector<polos::ecs::serialized_entity>&
{
    t_entities.push_back(
        polos::ecs::serialized_entity{
            .component_count   = static_cast<std::uint8_t>(t_entity.component_mask.count()),
            .component_types   = static_cast<std::uint32_t>(t_entity.component_mask.to_ullong()),
            .component_indices = {},
        });

    return t_entities;
}
