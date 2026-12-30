///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RESOURCE_STORAGE_HPP
#define POLOS_RESOURCE_STORAGE_HPP

#include "polos/polos_api.hpp"
#include "polos/resource/common.hpp"

#include <memory>
#include <unordered_map>
#include <utility>

namespace polos::resource
{

template<typename T>
class POLOS_API storage
{
public:
    using resource_type = T;
    using pointer       = std::shared_ptr<T>;
    using deleter       = void (*)(resource_type*);

    storage()  = default;
    ~storage() = default;

    storage(storage const&)                    = delete;
    storage(storage&&)                         = delete;
    auto operator=(storage const&) -> storage& = delete;
    auto operator=(storage&&) -> storage&      = delete;

    [[nodiscard]] auto add(resource_id const t_key, pointer t_resource) -> bool
    {
        return nullptr != t_resource && m_resources.emplace(t_key, std::move(t_resource)).second;
    }

    [[nodiscard]] auto get(resource_id const t_key) const -> pointer
    {
        return exists(t_key) ? m_resources.at(t_key) : nullptr;
    }

    [[nodiscard]] auto exists(resource_id const t_key) const -> bool
    {
        return m_resources.contains(t_key);
    }

    auto swap(storage& t_other) -> void
    {
        m_resources.swap(t_other.m_resources);
    }

    auto clear() -> void
    {
        m_resources.clear();
    }
private:
    std::unordered_map<resource_id, pointer> m_resources;
};
}// namespace polos::resource

#endif// POLOS_RESOURCE_STORAGE_HPP
