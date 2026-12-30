///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_ECS_VIEW_ITERATOR_HPP
#define POLOS_ECS_VIEW_ITERATOR_HPP

#include "polos/ecs/base_view.hpp"
#include "polos/ecs/component.hpp"
#include "polos/ecs/entity.hpp"

#include <cstddef>
#include <iterator>
#include <tuple>
#include <type_traits>

namespace polos::ecs
{

template<typename... C>
class view_iterator
{
    static constexpr bool kHandleOnly = sizeof...(C) == 0 || std::same_as<std::tuple<C...>, std::tuple<entity_handle>>;

    template<typename T>
    using element = std::conditional_t<std::same_as<T, entity_handle>, entity_handle, T*>;
public:
    using value_type        = std::conditional_t<kHandleOnly, entity_handle, std::tuple<element<C>...>>;
    using reference         = value_type;
    using difference_type   = std::ptrdiff_t;
    using iterator_category = std::input_iterator_tag;
    using iterator_concept  = std::forward_iterator_tag;

    view_iterator() = default;

    view_iterator(base_view<view_iterator> const* t_view, entity_index t_index)
        : m_index{t_index},
          m_view{t_view}
    {
        skip_non_matching_();
    }

    [[nodiscard]] static auto make_mask() -> std::bitset<kMaxComponents>
    {
        std::bitset<kMaxComponents> mask;
        (
            [&] {
                if constexpr (!std::same_as<C, entity_handle>)
                {
                    mask.set(static_cast<std::size_t>(C::kType));
                }
            }(),
            ...);
        return mask;
    }

    [[nodiscard]] auto operator*() const -> value_type
    {
        auto const handle = m_view->m_scene->get_entity_at_index(m_index);
        if constexpr (kHandleOnly)
        {
            return handle;
        }
        else
        {
            return {get_element_<C>(handle)...};
        }
    }

    [[nodiscard]] auto operator==(view_iterator const& t_other) const -> bool = default;

    auto operator++() -> view_iterator&
    {
        ++m_index;
        skip_non_matching_();
        return *this;
    }

    auto operator++(int) -> view_iterator
    {
        auto previous = *this;
        ++(*this);
        return previous;
    }
private:
    template<typename T>
    [[nodiscard]] auto get_element_(entity_handle t_handle) const -> element<T>
    {
        if constexpr (std::same_as<T, entity_handle>)
        {
            return t_handle;
        }
        else if constexpr (std::is_const_v<T>)
        {
            return m_view->m_scene->template get_component<std::remove_const_t<T>>(t_handle);
        }
        else
        {
            return m_view->m_scene->template get_mutable_component<T>(t_handle);
        }
    }

    auto skip_non_matching_() -> void
    {
        while (m_index < m_view->m_scene->get_entity_pool_size() && !m_view->matches_(m_index))
        {
            ++m_index;
        }
    }

    entity_index                    m_index{};
    base_view<view_iterator> const* m_view{nullptr};
};

}// namespace polos::ecs

#endif// POLOS_ECS_VIEW_ITERATOR_HPP
