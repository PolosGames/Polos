///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_ECS_BASE_VIEW_HPP
#define POLOS_ECS_BASE_VIEW_HPP

#include "polos/ecs/settings.hpp"
#include "polos/scene/scene.hpp"

#include <bitset>

namespace polos::ecs
{

template<typename Iterator>
class base_view
{
public:
    using iterator       = Iterator;
    using const_iterator = Iterator;

    virtual ~base_view() = default;

    [[nodiscard]] auto begin() const -> iterator
    {
        return iterator(this, 0U);
    }

    [[nodiscard]] auto end() const -> iterator
    {
        return iterator(this, m_scene->get_entity_pool_size());
    }

    [[nodiscard]] auto cbegin() const -> const_iterator
    {
        return begin();
    }

    [[nodiscard]] auto cend() const -> const_iterator
    {
        return end();
    }
protected:
    explicit base_view(scene::scene* t_scene, std::bitset<kMaxComponents> t_mask)
        : m_scene{t_scene},
          m_mask{t_mask}
    {}
private:
    friend Iterator;
    friend class scene::scene;

    [[nodiscard]] auto matches_(entity_index t_index) const -> bool
    {
        auto const* entity = m_scene->get_entity_data_by_index(t_index);
        return entity != nullptr && is_entity_valid(entity->handle) && entity->handle.index == t_index && (entity->component_mask & m_mask) == m_mask;
    }

    scene::scene*               m_scene;
    std::bitset<kMaxComponents> m_mask;
};

}// namespace polos::ecs

#endif// POLOS_ECS_BASE_VIEW_HPP
