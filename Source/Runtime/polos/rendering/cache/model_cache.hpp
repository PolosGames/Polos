///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_CACHE_MODEL_CACHE_HPP
#define POLOS_RENDERING_CACHE_MODEL_CACHE_HPP

#include "polos/polos_api.hpp"
#include "polos/rendering/resources/model.hpp"

#include <unordered_map>

namespace polos::rendering
{

class POLOS_API model_cache
{
public:
    [[nodiscard]] static auto get() -> model_cache&;

    struct creation_details
    {
    };

    model_cache();
    ~model_cache();

    model_cache(model_cache const&)                    = delete;
    auto operator=(model_cache const&) -> model_cache& = delete;

    auto create(creation_details const&) -> result<void>;
    auto destroy() -> void;

    auto               add_model(resource_id t_id, model t_model) -> void;
    [[nodiscard]] auto get_model(resource_id t_id) const -> model const*;
private:
    static model_cache* s_instance;

    std::unordered_map<resource_id, model> m_models;
};

}// namespace polos::rendering

#endif// POLOS_RENDERING_CACHE_MODEL_CACHE_HPP
