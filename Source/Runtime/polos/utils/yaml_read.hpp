///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_UTILS_YAML_READ_HPP
#define POLOS_UTILS_YAML_READ_HPP

#include <ryml/ryml.hpp>

#include <array>
#include <charconv>
#include <istream>
#include <iterator>
#include <string>
#include <string_view>
#include <type_traits>

namespace polos::utils::yaml
{

inline auto parse(std::istream& t_input) -> ryml::Tree
{
    std::string const text{std::istreambuf_iterator<char>{t_input}, std::istreambuf_iterator<char>{}};
    return ryml::parse_in_arena({text.data(), text.size()});
}

inline auto find(ryml::ConstNodeRef t_node, ryml::csubstr t_key) -> ryml::ConstNodeRef
{
    return t_node.readable() && t_node.is_map() ? t_node.find_child(t_key) : ryml::ConstNodeRef{};
}

inline auto scalar(ryml::ConstNodeRef t_node, std::string_view t_default = {}) -> std::string_view
{
    if (!t_node.readable() || !t_node.has_val() || t_node.val_is_null())
    {
        return t_default;
    }

    auto const value = t_node.val();
    return {value.str, value.len};
}

template<typename T>
auto read(ryml::ConstNodeRef t_node, T t_default = {}) -> T
{
    auto value = scalar(t_node);
    if constexpr (std::is_same_v<T, std::string_view>)
    {
        return scalar(t_node, t_default);
    }
    else if constexpr (std::is_same_v<T, bool>)
    {
        bool parsed{};
        if (c4::from_chars({value.data(), value.size()}, &parsed))
        {
            return parsed;
        }
    }
    else
    {
        if (value.starts_with('+'))
        {
            value.remove_prefix(1U);
        }
        if (!value.empty())
        {
            T          parsed{};
            auto const end          = value.data() + value.size();
            auto const [ptr, error] = std::from_chars(value.data(), end, parsed);
            if (error == std::errc{} && ptr == end)
            {
                return parsed;
            }
        }
    }
    return t_default;
}

template<typename T, std::size_t N>
auto read_array(ryml::ConstNodeRef t_node, std::array<T, N> t_default = {}) -> std::array<T, N>
{
    if (!t_node.readable() || !t_node.is_seq() || t_node.num_children() != N)
    {
        return t_default;
    }

    std::size_t index{};
    for (auto child : t_node.children())
    {
        t_default[index] = read(child, t_default[index]);
        ++index;
    }
    return t_default;
}

}// namespace polos::utils::yaml

#endif// POLOS_UTILS_YAML_READ_HPP
