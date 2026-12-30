///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/rendering/cache/model_cache.hpp"

#include <utility>

namespace polos::rendering
{

model_cache* model_cache::s_instance = nullptr;

auto model_cache::get() -> model_cache&
{
    return *s_instance;
}

model_cache::model_cache()
{
    s_instance = this;
}

model_cache::~model_cache()
{
    s_instance = nullptr;
}

auto model_cache::create(creation_details const&) -> result<void>
{
    return {};
}

auto model_cache::destroy() -> void
{
    m_models.clear();
}

auto model_cache::add_model(resource_id t_id, model t_model) -> void
{
    m_models.try_emplace(t_id, std::move(t_model));
}

auto model_cache::get_model(resource_id t_id) const -> model const*
{
    auto const found = m_models.find(t_id);
    return found != m_models.end() ? &found->second : nullptr;
}

}// namespace polos::rendering
