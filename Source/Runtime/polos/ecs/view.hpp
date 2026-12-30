///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_ECS_VIEW_HPP
#define POLOS_ECS_VIEW_HPP

#include "polos/ecs/base_view.hpp"
#include "polos/ecs/component.hpp"
#include "polos/ecs/view_iterator.hpp"

#include <tuple>
#include <type_traits>

namespace polos::ecs
{

template<component... C>
struct read
{
};

template<component... C>
struct write
{
};

namespace detail
{
template<typename T>
    requires(component<T> || std::same_as<T, entity_handle>)
auto view_elements(std::type_identity<T>) -> std::tuple<T>;

template<component... C>
auto view_elements(std::type_identity<read<C...>>) -> std::tuple<C const...>;

template<component... C>
auto view_elements(std::type_identity<write<C...>>) -> std::tuple<C...>;

template<typename... C>
auto iterator_for(std::tuple<C...>) -> view_iterator<C...>;

template<typename... Access>
using view_iterator_for = decltype(iterator_for(std::tuple_cat(view_elements(std::type_identity<Access>{})...)));
}// namespace detail

// A handle-only view yields EntityHandle values. Other views yield tuples in
// declaration order, with const pointers for Read and mutable pointers for Write.
// View<EntityHandle>
// View<EntityHandle, Read<TransformComponent>, Write<MeshRendererComponent>>
// View<Write<TransformComponent, MeshRendererComponent>, Read<VisibilityComponent>>
template<typename... Access>
class view : public base_view<detail::view_iterator_for<Access...>>
{
    using iterator = detail::view_iterator_for<Access...>;
public:
    view() = delete;

    explicit view(scene::scene* t_scene)
        : base_view<iterator>{t_scene, iterator::make_mask()}
    {}

    ~view() override = default;
};

}// namespace polos::ecs

#endif// POLOS_ECS_VIEW_HPP
