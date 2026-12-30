///
/// Copyright (c) 2026 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/utils/string_map.hpp"

#include "polos/utils/constexpr_map.hpp"

#include <array>
#include <mutex>
#include <string>
#include <unordered_map>

namespace polos::utils
{
namespace
{

consteval auto string_entry(std::string_view t_string) -> pair<string_id, std::string_view>
{
    return {.first = str_hash64(t_string), .second = t_string};
}

constexpr constexpr_map kKnownStrings{std::array{
    string_entry("Scene"),
    string_entry("SceneRoot"),
    string_entry("New Entity"),
    string_entry("Editor Camera"),

    string_entry("texture.Default"),
    string_entry("material.Default"),
    string_entry("pipeline.cube"),
    string_entry("model.suzanne"),

    string_entry("BeginFrame"),
    string_entry("EndFrame"),
    string_entry("EngineTerminate"),
    string_entry("EngineUpdate"),
    string_entry("KeyPress"),
    string_entry("KeyRelease"),
    string_entry("MouseInput"),
    string_entry("MouseMove"),
    string_entry("ProcessInput"),
    string_entry("RenderUpdate"),
    string_entry("SystemCreated"),
    string_entry("WindowClose"),
    string_entry("WindowFocus"),
    string_entry("WindowFramebufferResize"),
}};

struct string_registry
{
    string_registry()
    {
        strings.reserve(kKnownStrings.data.size());
        for (auto const& [id, name] : kKnownStrings.data)
        {
            strings.try_emplace(id, name);
        }
    }

    std::mutex                                 mutex;
    std::unordered_map<string_id, std::string> strings;
};

auto registry() -> string_registry&
{
    static string_registry s_registry;
    return s_registry;
}

}// namespace

auto str_hash64_runtime(std::string_view t_string) -> string_id
{
    auto const             strid = str_hash64(t_string);
    auto&                  reg   = registry();
    std::scoped_lock const lock{reg.mutex};
    reg.strings.try_emplace(strid, t_string);
    return strid;
}

auto register_string(std::string_view t_string) -> string_id
{
    return str_hash64_runtime(t_string);
}

auto get_string_from_id(string_id t_id) -> std::string_view
{
    auto&                  reg = registry();
    std::scoped_lock const lock{reg.mutex};
    auto const             found = reg.strings.find(t_id);
    return found != reg.strings.end() ? std::string_view{found->second} : std::string_view{};
}

}// namespace polos::utils
