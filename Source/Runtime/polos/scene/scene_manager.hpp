///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_SCENE_SCENE_MANAGER_HPP
#define POLOS_SCENE_SCENE_MANAGER_HPP

#include "polos/polos_api.hpp"
#include "polos/utils/error_code.hpp"
#include "polos/utils/pair.hpp"
#include "polos/utils/string_id.hpp"

#include <filesystem>
#include <memory>
#include <vector>

namespace polos::core
{
class engine;
}

namespace polos::scene
{

class scene;
struct scene_snapshot;

class POLOS_API scene_manager
{
public:
    [[nodiscard]] static auto get() -> scene_manager&;

    scene_manager();
    ~scene_manager();

    scene_manager(scene_manager const&)                    = delete;
    scene_manager(scene_manager&&)                         = delete;
    auto operator=(scene_manager const&) -> scene_manager& = delete;
    auto operator=(scene_manager&&) -> scene_manager&      = delete;

    auto create_scene(std::string_view t_name = "Scene", bool t_editor_camera = false) -> scene*;
    auto make_current_scene(utils::string_id t_name) -> bool;
    auto get_current_scene() -> scene*;

    auto query_scene(utils::string_id t_name) -> utils::pair<scene*, bool>;

    [[nodiscard]] auto        save_current_scene() -> result<bool>;
    [[nodiscard]] auto        take_current_scene_snapshot() -> result<std::shared_ptr<scene_snapshot const>>;
    [[nodiscard]] static auto save_scene_snapshot(scene_snapshot const& t_snapshot) -> result<bool>;
    auto                      load_scene(std::string_view t_scene) -> scene*;
private:
    auto serialize_entity_();

    friend class scene_serialization_test;

    static scene_manager* s_instance;
    scene*                m_current_scene{nullptr};

    std::vector<std::unique_ptr<scene>> m_scenes;
};
}// namespace polos::scene

#endif// POLOS_SCENE_SCENE_MANAGER_HPP
