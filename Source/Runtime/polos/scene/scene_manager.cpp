///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/scene/scene_manager.hpp"

#include "polos/ecs/component.hpp"
#include "polos/ecs/component_types.hpp"
#include "polos/ecs/components/info_component.hpp"
#include "polos/ecs/components/light_component.hpp"
#include "polos/logging/log_macros.hpp"
#include "polos/scene/scene.hpp"
#include "polos/scene/scene_error_domain.hpp"
#include "polos/utils/assert.hpp"
#include "polos/utils/string_map.hpp"
#include "polos/utils/yaml_read.hpp"

#include <ryml/ryml_std.hpp>

#include <algorithm>
#include <array>
#include <fstream>
#include <span>
#include <string>
#include <system_error>

namespace polos::scene
{

namespace
{
// struct ComponentHeader
// {
//     std::uint8_t  type{0U};
//     std::uint64_t end{0U};
// };

// struct SceneHeader
// {
//     std::uint64_t                               entitiesEnd{0U};
//     std::array<ComponentHeader, kMaxComponents> componentHeaders;
// };

// constexpr std::uint32_t kSceneStart{sizeof(SceneHeader)};
// // Name + Active Camera's Entity(EntityIndex)
// constexpr std::uint32_t kSceneEnd = kSceneStart + sizeof(utils::string_id) + sizeof(EntityIndex);

// template<ComponentType Type>
// auto LoadComponentSection(
//     std::ifstream&                    tFile,
//     Scene&                            tScene,
//     SceneHeader const&                tHeader,
//     std::span<SerializedEntity const> tEntities) -> bool
// {
//     using ComponentT             = typename ComponentEnumToType<Type>::Type;
//     constexpr auto typeIndex     = static_cast<std::size_t>(Type);
//     constexpr auto componentMask = std::uint32_t{1} << typeIndex;

//     auto const sectionStart = tHeader.componentHeaders[typeIndex - 1U].end;
//     tFile.seekg(static_cast<std::streamoff>(sectionStart));
//     if (!tFile)
//     {
//         return false;
//     }

//     for (EntityIndex entityIndex{1U}; entityIndex < tEntities.size(); ++entityIndex)
//     {
//         if ((tEntities[entityIndex].componentTypes & componentMask) == 0U)
//         {
//             continue;
//         }

//         ComponentT component{};
//         if (!tFile.read(reinterpret_cast<char*>(&component), sizeof(component)))
//         {
//             return false;
//         }

//         auto const entity = tScene.GetEntityAtIndex(entityIndex);
//         if (tScene.AddComponent(entity, component) == nullptr)
//         {
//             return false;
//         }
//     }
//     return true;
// }

// constexpr std::array kComponentLoaders{
//     &LoadComponentSection<ComponentType::kVisibility>,
//     &LoadComponentSection<ComponentType::kCamera>,
//     &LoadComponentSection<ComponentType::kTransform>,
//     &LoadComponentSection<ComponentType::kEditorCameraController>,
//     &LoadComponentSection<ComponentType::kMeshRenderer>,
// };

void write_id(ryml::NodeRef t_node, utils::string_id t_id)
{
    auto const name = utils::get_string_from_id(t_id);
    if (!name.empty())
    {
        t_node << ryml::csubstr{name.data(), name.size()};
        t_node |= ryml::VAL_DQUO;
        return;
    }
    t_node << t_id;
    t_node.set_val_tag("!id");
}

auto read_id(ryml::ConstNodeRef t_node) -> utils::string_id
{
    if (t_node.readable() && t_node.has_val_tag() && t_node.val_tag() == "!id")
    {
        return utils::yaml::read<utils::string_id>(t_node);
    }
    return utils::register_string(utils::yaml::scalar(t_node));
}

void write_vec3(ryml::NodeRef t_node, glm::vec3 t_value)
{
    t_node |= ryml::SEQ;
    t_node |= ryml::FLOW_SL;
    t_node.append_child() << t_value.x;
    t_node.append_child() << t_value.y;
    t_node.append_child() << t_value.z;
}

template<typename T>
auto read_field(ryml::ConstNodeRef t_node, char const* t_key, T t_default) -> T
{
    return utils::yaml::read(utils::yaml::find(t_node, ryml::to_csubstr(t_key)), t_default);
}

auto read_vec3(ryml::ConstNodeRef t_node, char const* t_key, glm::vec3 t_default) -> glm::vec3
{
    auto const value = utils::yaml::read_array(utils::yaml::find(t_node, ryml::to_csubstr(t_key)), std::array{t_default.x, t_default.y, t_default.z});
    return {value[0], value[1], value[2]};
}

auto write_components(scene& t_scene, ecs::entity_handle t_handle, ryml::NodeRef t_entity) -> void
{
    if (t_scene.has_component<ecs::transform_component>(t_handle))
    {
        auto const& value = *t_scene.get_component<ecs::transform_component>(t_handle);
        auto        node  = t_entity["transform"];
        node |= ryml::MAP;
        write_vec3(node["position"], value.position);
        write_vec3(node["rotation"], value.rotation);
        node["scale"] << value.scale;
    }
    if (t_scene.has_component<ecs::mesh_renderer_component>(t_handle))
    {
        auto const& value = *t_scene.get_component<ecs::mesh_renderer_component>(t_handle);
        auto        node  = t_entity["mesh_renderer"];
        node |= ryml::MAP;
        write_id(node["mesh"], value.mesh_id);
        write_id(node["material"], value.material_id);
    }
    if (t_scene.has_component<ecs::visibility_component>(t_handle))
    {
        auto node = t_entity["visibility"];
        node |= ryml::MAP;
        node["isVisible"].set_val(t_scene.get_component<ecs::visibility_component>(t_handle)->is_visible ? "true" : "false");
    }
    if (t_scene.has_component<ecs::light_component>(t_handle))
    {
        auto const& value = *t_scene.get_component<ecs::light_component>(t_handle);
        auto        node  = t_entity["light"];
        node |= ryml::MAP;
        write_vec3(node["color"], value.color);
        node["ambientFactor"] << value.ambient_factor;
        node["specularFactor"] << value.specular_factor;
        node["isSky"] << value.is_sky;
    }
}

auto write_camera(camera const& t_camera, ryml::NodeRef t_node) -> void
{
    t_node |= ryml::MAP;
    write_id(t_node["name"], t_camera.name);
    write_vec3(t_node["position"], t_camera.position);
    write_vec3(t_node["rotation"], t_camera.rotation);
    t_node["cameraType"].set_val(t_camera.type == camera_type::kOrtho ? ryml::csubstr{"orthographic"} : ryml::csubstr{"perspective"});
    t_node["nearZ"] << t_camera.near_z;
    t_node["farZ"] << t_camera.far_z;
    t_node["fov"] << t_camera.fov;
    t_node["size"] << t_camera.size;
    if (t_camera.controller.enabled)
    {
        auto controller = t_node["editorCameraController"];
        controller |= ryml::MAP;
        controller["moveSpeed"] << t_camera.controller.move_speed;
        controller["lookSensitivity"] << t_camera.controller.look_sensitivity;
    }
}

auto read_camera(ryml::ConstNodeRef t_node, camera& t_out) -> bool
{
    if (!t_node.readable() || !t_node.is_map())
    {
        return false;
    }

    std::string_view type_str = read_field<std::string_view>(t_node, "cameraType", "perspective");
    if (type_str != "perspective" && type_str != "orthographic")
    {
        return false;
    }

    camera const defaults{};
    t_out          = defaults;
    t_out.name     = read_id(utils::yaml::find(t_node, "name"));
    t_out.position = read_vec3(t_node, "position", defaults.position);
    t_out.rotation = read_vec3(t_node, "rotation", defaults.rotation);
    t_out.type     = type_str == "orthographic" ? camera_type::kOrtho : camera_type::kPerspective;
    t_out.near_z   = read_field(t_node, "nearZ", defaults.near_z);
    t_out.far_z    = read_field(t_node, "farZ", defaults.far_z);
    t_out.fov      = read_field(t_node, "fov", defaults.fov);
    t_out.size     = read_field(t_node, "size", defaults.size);

    if (auto const controller = utils::yaml::find(t_node, "editorCameraController"); controller.readable())
    {
        if (!controller.is_map())
        {
            return false;
        }
        t_out.controller.enabled          = true;
        t_out.controller.move_speed       = read_field(controller, "moveSpeed", defaults.controller.move_speed);
        t_out.controller.look_sensitivity = read_field(controller, "lookSensitivity", defaults.controller.look_sensitivity);
    }

    return true;
}

template<typename Reader>
auto read_component(scene& t_scene, ecs::entity_handle t_handle, ryml::ConstNodeRef t_node, Reader t_read) -> bool
{
    if (!t_node.readable())
    {
        return true;
    }
    if (!t_node.is_map())
    {
        return false;
    }
    return t_scene.add_component(t_handle, t_read(t_node)) != nullptr;
}

auto read_components(scene& t_scene, ecs::entity_handle t_handle, ryml::ConstNodeRef t_entity) -> bool
{
    auto const read = [&](char const* t_key, auto t_read) {
        return read_component(t_scene, t_handle, utils::yaml::find(t_entity, ryml::to_csubstr(t_key)), t_read);
    };

    return read("transform", [](ryml::ConstNodeRef t_node) {
        ecs::transform_component value{};
        value.position   = read_vec3(t_node, "position", value.position);
        value.rotation   = read_vec3(t_node, "rotation", value.rotation);
        auto const scale = utils::yaml::find(t_node, "scale");
        if (scale.readable() && scale.is_seq())
        {
            value.scale = utils::yaml::read(scale[0], value.scale);
        }
        else
        {
            value.scale = utils::yaml::read(scale, value.scale);
        }
        return value;
    }) && read("mesh_renderer", [](ryml::ConstNodeRef t_node) {
        ecs::mesh_renderer_component value{.mesh_id = read_id(utils::yaml::find(t_node, "mesh"))};
        if (auto const material = utils::yaml::find(t_node, "material"); material.readable())
        {
            value.material_id = read_id(material);
        }
        return value;
    }) && read("visibility", [](ryml::ConstNodeRef t_node) {
        ecs::visibility_component value{};
        value.is_visible = read_field(t_node, "isVisible", value.is_visible);
        return value;
    }) && read("light", [](ryml::ConstNodeRef t_node) {
        ecs::light_component value{};
        value.color           = read_vec3(t_node, "color", value.color);
        value.ambient_factor  = read_field(t_node, "ambientFactor", value.ambient_factor);
        value.specular_factor = read_field(t_node, "specularFactor", value.specular_factor);
        value.is_sky          = read_field(t_node, "isSky", value.is_sky);
        return value;
    });
}

}// namespace

scene_manager* scene_manager::s_instance = nullptr;

auto scene_manager::get() -> scene_manager&
{
    return *s_instance;
}

scene_manager::scene_manager()
{
    s_instance = this;
}

scene_manager::~scene_manager()
{
    s_instance = nullptr;
}

auto scene_manager::create_scene(std::string_view const t_name, bool t_editor_camera) -> scene*
{
    auto& created = m_scenes.emplace_back(std::make_unique<scene>(utils::register_string(t_name), t_editor_camera));
    make_current_scene(created->name);
    return created.get();
}

auto scene_manager::make_current_scene(utils::string_id const t_name) -> bool
{
    if (auto result = query_scene(t_name); result.second)
    {
        m_current_scene = result.first;
        return true;
    }

    return false;
}

auto scene_manager::query_scene(utils::string_id const t_name) -> utils::pair<scene*, bool>
{
    auto itr = std::ranges::find(m_scenes, t_name, &scene::name);
    if (itr == m_scenes.end())
    {
        LogError("Failed to find requested scene in scene library.");
        return {.first = nullptr, .second = false};
    }

    return {.first = itr->get(), .second = true};
}

auto scene_manager::get_current_scene() -> scene*
{
    return m_current_scene;
}

struct scene_snapshot
{
    std::filesystem::path destination;
    ryml::Tree            document;
};

auto scene::take_snapshot() -> result<std::shared_ptr<scene_snapshot const>>
{
    auto const destination = utils::get_string_from_id(name);
    if (destination.empty())
    {
        return error_type{scene_errc::kMissingScenePath};
    }

    std::vector<ecs::entity_index>  indices(m_entities_head, ecs::kInvalidEntityIndex);
    std::vector<ecs::entity_handle> handles;
    handles.reserve(m_total_entities);
    for (ecs::entity_index i{0U}; i < m_entities_head; ++i)
    {
        auto const handle = m_entities[i].handle;
        if (is_entity_valid_(handle))
        {
            indices[i] = static_cast<ecs::entity_index>(handles.size());
            handles.push_back(handle);
        }
    }

    ryml::Tree document;
    auto       root = document.rootref();
    root |= ryml::MAP;
    auto entities = root["scene"];
    entities |= ryml::SEQ;
    for (auto const handle : handles)
    {
        auto entity = entities.append_child();
        entity |= ryml::MAP;
        auto info = entity["info"];
        info |= ryml::MAP;
        write_id(info["debugName"], get_component_<ecs::info_component>(handle.index)->debug_name);

        auto children = info["children"];
        children |= ryml::SEQ;
        children |= ryml::FLOW_SL;
        for (auto child = get_child(handle); ecs::is_entity_valid(child); child = get_next_sibling(child))
        {
            children.append_child() << indices[child.index];
        }
        write_components(*this, handle, entity);
    }

    std::vector<camera_index> camera_indices(m_cameras_head, kInvalidCameraIndex);
    auto                      cameras_node = root["cameras"];
    cameras_node |= ryml::SEQ;
    camera_index serialized_camera_count{0U};
    for (camera_index i{0U}; i < m_cameras_head; ++i)
    {
        auto const handle = m_cameras[i].handle;
        if (is_camera_valid_(handle))
        {
            camera_indices[i] = serialized_camera_count++;
            write_camera(m_cameras[i].data, cameras_node.append_child());
        }
    }

    if (is_camera_valid_(active_camera))
    {
        root["activeCamera"] << camera_indices[active_camera.index];
    }
    else
    {
        root["activeCamera"].set_val("null");
    }

    return std::make_shared<scene_snapshot const>(std::filesystem::path(destination), std::move(document));
}

auto scene_manager::take_current_scene_snapshot() -> result<std::shared_ptr<scene_snapshot const>>
{
    if (m_current_scene == nullptr)
    {
        return error_type{scene_errc::kNoCurrentScene};
    }
    return m_current_scene->take_snapshot();
}

auto scene_manager::save_current_scene() -> result<bool>
{
    auto snapshot = take_current_scene_snapshot();
    if (!snapshot)
    {
        return error_type{snapshot.error()};
    }
    return save_scene_snapshot(**snapshot);
}

auto scene_manager::save_scene_snapshot(scene_snapshot const& t_snapshot) -> result<bool>
{
    auto const output = ryml::emitrs_yaml<std::string>(t_snapshot.document);
    if (output.empty())
    {
        return error_type{scene_errc::kSceneSerializationFailed};
    }

    auto temporary = t_snapshot.destination;
    temporary += ".tmp";

    std::ofstream file(temporary, std::ios::noreplace);
    if (!file)
    {
        return error_type{scene_errc::kSceneFileOpenFailed};
    }

    file << output;
    file.close();

    std::error_code error;
    if (!file)
    {
        std::filesystem::remove(temporary, error);
        return error_type{scene_errc::kSceneFileWriteFailed};
    }

    std::filesystem::rename(temporary, t_snapshot.destination, error);
    if (error)
    {
        std::filesystem::remove(temporary, error);
        return error_type{scene_errc::kSceneFileReplaceFailed};
    }
    return true;
}

auto scene_manager::load_scene(std::string_view const t_scene) -> scene*
{
    std::ifstream file{std::filesystem::path(t_scene)};
    if (!file)
    {
        LogError("Could not open scene: {}", t_scene);
        return nullptr;
    }

    auto const tree     = utils::yaml::parse(file);
    auto const document = tree.crootref();
    if (!document.readable() || !document.is_map())
    {
        LogError("Invalid document in scene: {}", t_scene);
        return nullptr;
    }

    auto const entity_sequence = utils::yaml::find(document, "scene");
    if (!entity_sequence.readable() || !entity_sequence.is_seq() || !entity_sequence.has_children() ||
        entity_sequence.num_children() > ecs::settings::kMaxEntities)
    {
        LogError("Invalid entity sequence in scene: {}", t_scene);
        return nullptr;
    }

    std::vector<ryml::ConstNodeRef> entities;
    entities.reserve(entity_sequence.num_children());
    for (auto entity : entity_sequence.children())
    {
        entities.push_back(entity);
    }

    auto scene = std::make_unique<polos::scene::scene>(utils::register_string(t_scene), false);
    // Allocate in file order, even when an entity refers to a parent at a higher index.
    for (ecs::entity_index i{0U}; i < entities.size(); ++i)
    {
        auto const entity = entities[i];
        auto const info   = utils::yaml::find(entity, "info");
        auto const name   = read_id(utils::yaml::find(info, "debugName"));
        if (i == 0U)
        {
            scene->get_component_<ecs::info_component>(scene->scene_root.index)->debug_name = name;
            continue;
        }

        auto const handle = scene->new_entity_();
        scene->add_component_(handle.index, ecs::info_component{.debug_name = name, .graph_handle = kInvalidSceneGraphHandle});
    }

    // Visit from the root so each parent already has a graph handle when its children are attached.
    std::vector<ecs::entity_index> parents{0U};
    parents.reserve(entities.size());
    for (std::size_t i{0U}; i < parents.size(); ++i)
    {
        auto const parent   = parents[i];
        auto*      info     = scene->get_component_<ecs::info_component>(parent);
        auto const children = utils::yaml::find(utils::yaml::find(entities[parent], "info"), "children");
        if (!children.readable())
        {
            continue;
        }
        if (!children.is_seq() || children.num_children() >= entities.size())
        {
            LogError("Invalid children for entity {} in scene {}", parent, t_scene);
            return nullptr;
        }

        // AddChild prepends. Attach in reverse to reproduce the listed sibling order.
        for (auto node = children.last_child(); node.readable(); node = node.prev_sibling())
        {
            auto const child = utils::yaml::read(node, ecs::kInvalidEntityIndex);
            if (child == 0U || child >= entities.size())
            {
                LogError("Invalid child index {} in scene {}", child, t_scene);
                return nullptr;
            }

            auto* child_info = scene->get_component_<ecs::info_component>(child);
            if (child_info->graph_handle != kInvalidSceneGraphHandle)
            {
                LogError("Entity {} occurs more than once in the hierarchy in scene {}", child, t_scene);
                return nullptr;
            }

            auto const handle        = scene->get_entity_at_index(child);
            child_info->graph_handle = scene->m_scene_graph.add_child(info->graph_handle, handle);
            if (child_info->graph_handle == kInvalidSceneGraphHandle)
            {
                return nullptr;
            }

            ++info->child_count;
            parents.push_back(child);
            scene->m_render_data.mesh_instance_changes.push_back(handle);
        }
    }

    if (parents.size() != entities.size())
    {
        LogError("Scene {} contains entities outside the root hierarchy", t_scene);
        return nullptr;
    }

    for (ecs::entity_index i{0U}; i < entities.size(); ++i)
    {
        if (!read_components(*scene, scene->get_entity_at_index(i), entities[i]))
        {
            LogError("Invalid components for entity {} in scene {}", i, t_scene);
            return nullptr;
        }
    }

    std::vector<camera_handle> loaded_cameras;
    if (auto const cameras_node = utils::yaml::find(document, "cameras"); cameras_node.readable())
    {
        if (!cameras_node.is_seq() || cameras_node.num_children() > ecs::settings::kMaxCameras)
        {
            LogError("Invalid cameras sequence in scene {}", t_scene);
            return nullptr;
        }
        loaded_cameras.reserve(cameras_node.num_children());
        for (auto cam_node : cameras_node.children())
        {
            camera cam_data{};
            if (!read_camera(cam_node, cam_data))
            {
                LogError("Invalid camera entry in scene {}", t_scene);
                return nullptr;
            }
            auto const handle = scene->create_camera(cam_data);
            if (!is_camera_valid(handle))
            {
                return nullptr;
            }
            loaded_cameras.push_back(handle);
        }
    }

    if (auto const active_camera = utils::yaml::find(document, "activeCamera");
        active_camera.readable() && !(active_camera.has_val() && active_camera.val_is_null()))
    {
        auto const index = utils::yaml::read(active_camera, kInvalidCameraIndex);
        if (index >= loaded_cameras.size() || !scene->set_active_camera(loaded_cameras[index]))
        {
            LogError("Invalid active camera in scene {}", t_scene);
            return nullptr;
        }
    }

    m_current_scene = m_scenes.emplace_back(std::move(scene)).get();
    return m_current_scene;
}

// auto SceneManager::SaveScene(utils::string_id const tName) -> bool
// {
//     auto itr = std::ranges::find(mScenes, tName, &Scene::name);
//     if (itr == mScenes.end())
//     {
//         return false;
//     }

//     Scene* scene = itr->get();

//     // First order entities on a DFS basis
//     std::vector<EntityIndex> dfsEntities;
//     dfsEntities.reserve(scene->mTotalEntities);

//     {
//         EntityIndex currentIndex{0U};
//         auto&       sceneGraph = scene->mSceneGraph;

//         // Reorder entities with dfs
//         while (dfsEntities.size() < scene->mTotalEntities)
//         {
//             dfsEntities.push_back(currentIndex);

//             auto child = sceneGraph.GetChild(scene->getComponent<InfoComponent>(currentIndex)->graphHandle);
//             if (kInvalidEntityHandle != child)
//             {
//                 currentIndex = child.index;
//                 continue;
//             }

//             // traverse up to find another sibling
//             while (true)
//             {
//                 auto sibling = sceneGraph.GetNextSibling(scene->getComponent<InfoComponent>(currentIndex)->graphHandle);
//                 if (kInvalidEntityHandle != sibling)
//                 {
//                     currentIndex = sibling.index;
//                     break;
//                 }

//                 auto parent = sceneGraph.GetParent(scene->getComponent<InfoComponent>(currentIndex)->graphHandle);
//                 if (parent == kInvalidEntityHandle)// sceneRoot, also currentIndex == 0
//                 {
//                     break;
//                 }

//                 currentIndex = parent.index;
//             }

//             if (currentIndex == 0)
//             {
//                 break;
//             }
//         }
//     }

//     SceneHeader header{};
//     header.entitiesEnd = kSceneEnd + (sizeof(SerializedEntity) * dfsEntities.size());

//     std::uint64_t componentEnd = header.entitiesEnd;
//     for (std::uint8_t i{0U}; i < kMaxComponents; ++i)
//     {
//         header.componentHeaders[i].type = i;
//         header.componentHeaders[i].end =
//             componentEnd + (static_cast<std::uint64_t>(scene->mComponentPools[i].GetTotalComponents()) *
//                                static_cast<std::uint64_t>(scene->mComponentPools[i].elemSize));

//         componentEnd = header.componentHeaders[i].end;
//     }

//     std::vector<SerializedEntity> serializedEntities;
//     serializedEntities.reserve(dfsEntities.size());

//     std::array<std::uint32_t, kMaxComponents> componentCounts{};
//     for (std::size_t i{0U}; i < dfsEntities.size(); i++)
//     {
//         serializedEntities << scene->mEntities[dfsEntities[i]];

//         for (std::uint8_t type{0U}; type < kMaxComponents; ++type)
//         {
//             if ((serializedEntities.back().componentTypes & (std::uint32_t{1} << type)) != 0U)
//             {
//                 serializedEntities.back().componentIndices[type] = componentCounts[type]++;
//             }
//         }
//     }

//     EntityIndex activeCamera{kInvalidEntityIndex};
//     if (scene->isEntityValid(scene->activeCamera))
//     {
//         auto const camera = std::ranges::find(dfsEntities, scene->activeCamera.index);
//         if (camera != dfsEntities.end())
//         {
//             activeCamera = static_cast<EntityIndex>(camera - dfsEntities.begin());
//         }
//     }

//     auto const path = std::filesystem::path{utils::GetStringFromID(tName)};

//     std::ofstream file{path, std::ios::binary | std::ios::trunc};
//     if (!file.is_open())
//     {
//         return false;
//     }

//     file.write(reinterpret_cast<char const*>(&header), sizeof(SceneHeader));
//     file.write(reinterpret_cast<char const*>(&scene->name), sizeof(utils::string_id));
//     file.write(reinterpret_cast<char const*>(&activeCamera), sizeof(EntityIndex));
//     file.write(
//         reinterpret_cast<char const*>(serializedEntities.data()),
//         static_cast<std::streamsize>(serializedEntities.size() * sizeof(SerializedEntity)));

//     for (std::uint8_t cType{0U}; cType < kMaxComponents; ++cType)
//     {
//         auto const&   pool          = scene->mComponentPools[cType];
//         auto const    componentSize = pool.elemSize;
//         std::uint32_t componentIndex{0U};
//         for (std::size_t e{0U}; e < serializedEntities.size(); ++e)
//         {
//             if ((serializedEntities[e].componentTypes & (std::uint32_t{1} << cType)) == 0U)
//             {
//                 continue;
//             }

//             auto const* source = static_cast<std::uint8_t const*>(pool.mData) + (dfsEntities[e] * componentSize);
//             file.write(reinterpret_cast<char const*>(source), static_cast<std::streamsize>(componentSize));
//             ++componentIndex;
//         }
//         if (componentIndex != pool.GetTotalComponents() ||
//             file.tellp() != static_cast<std::streamoff>(header.componentHeaders[cType].end))
//         {
//             return false;
//         }
//     }

//     file.close();
//     return !file.fail();
// }

// auto SceneManager::LoadScene(std::string_view const tScene) -> Scene*
// {
//     std::unique_ptr<Scene> owned{new Scene{"Scene"_sid, false}};
//     auto*                  scene = owned.get();

//     SceneHeader header{};

//     std::filesystem::path const path = tScene;

//     std::ifstream file(path, std::ios::binary);
//     if (!file.is_open())
//     {
//         LogError("Could not open scene {}!", path.filename().string());
//         return nullptr;
//     }

//     EntityIndex activeCamera{kInvalidEntityIndex};
//     file.read(reinterpret_cast<char*>(&header), sizeof(SceneHeader));
//     file.read(reinterpret_cast<char*>(&scene->name), sizeof(utils::string_id));
//     file.read(reinterpret_cast<char*>(&activeCamera), sizeof(EntityIndex));
//     scene->activeCamera = EntityHandle{.index = activeCamera, .version = 0U};

//     auto const                    entitiesSize = header.entitiesEnd - kSceneEnd;
//     std::vector<SerializedEntity> serializedEntities(entitiesSize / sizeof(SerializedEntity));
//     file.read(reinterpret_cast<char*>(serializedEntities.data()), static_cast<std::streamsize>(entitiesSize));

//     auto const infoCompStart = header.entitiesEnd;
//     auto const infoCompEnd   = header.componentHeaders[0U].end;

//     auto const infoCompSize  = infoCompEnd - infoCompStart;
//     auto const infoCompCount = infoCompSize / sizeof(InfoComponent);

//     std::vector<InfoComponent> infoComponents(infoCompCount);
//     file.read(reinterpret_cast<char*>(infoComponents.data()), static_cast<std::streamsize>(infoCompSize));

//     {
//         auto& sceneGraph = scene->mSceneGraph;

//         EntityHandle               currentEntity{scene->sceneRoot};
//         std::uint32_t              serializedEntitiesIdx{1U};
//         std::vector<std::uint32_t> childCounts;
//         childCounts.push_back(infoComponents[serializedEntities[0U].componentIndices[0U]].childCount);

//         while (scene->mTotalEntities < serializedEntities.size())
//         {
//             currentEntity     = scene->NewEntity(EntityHandle{.index = currentEntity.index, .version = 0U});
//             auto* currentInfo = scene->getComponent<InfoComponent>(currentEntity.index);

//             currentInfo->debugName =
//                 infoComponents[serializedEntities[serializedEntitiesIdx].componentIndices[0U]].debugName;

//             childCounts.push_back(
//                 infoComponents[serializedEntities[serializedEntitiesIdx].componentIndices[0U]].childCount);

//             serializedEntitiesIdx++;
//             if (0 != childCounts.back())
//             {
//                 continue;
//             }

//             while (true)
//             {
//                 currentEntity = scene->GetParent(currentEntity);

//                 if (kInvalidEntityHandle == currentEntity)// no more children of sceneRoot
//                 {
//                     break;
//                 }

//                 childCounts.pop_back();
//                 auto remainingSibling = childCounts.back() - 1;
//                 if (0 != remainingSibling)
//                 {
//                     --childCounts.back();
//                     break;
//                 }
//             }
//         }

//         // NewEntity prepends we reverse each list to restore DFS sibling order.
//         for (auto& parent : sceneGraph.mNodes)
//         {
//             auto previous = SceneGraph::kInvalidIndex;
//             auto current  = parent.leftChild;
//             while (current != SceneGraph::kInvalidIndex)
//             {
//                 auto&      child      = sceneGraph.mNodes[current];
//                 auto const next       = child.rightSibling;
//                 child.rightSibling    = previous;
//                 child.previousSibling = next;
//                 previous              = current;
//                 current               = next;
//             }
//             parent.leftChild = previous;
//         }
//     }

//     for (auto const load : kComponentLoaders)
//     {
//         if (!load(file, *scene, header, serializedEntities))
//         {
//             return nullptr;
//         }
//     }

//     mScenes.push_back(std::move(owned));
//     mCurrentScene = scene;
//     return scene;
// }

}// namespace polos::scene
