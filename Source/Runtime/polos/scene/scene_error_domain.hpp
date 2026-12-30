///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_SCENE_SCENE_ERROR_DOMAIN_HPP
#define POLOS_SCENE_SCENE_ERROR_DOMAIN_HPP

#include "polos/utils/error_code.hpp"

#include <array>
#include <cstddef>

namespace polos::scene
{
enum class scene_errc : utils::error_domain::code_type
{
    kNoCurrentScene,
    kMissingScenePath,
    kSceneSerializationFailed,
    kSceneFileOpenFailed,
    kSceneFileWriteFailed,
    kSceneFileReplaceFailed,
};

class scene_error_domain final : public utils::error_domain
{
public:
    constexpr scene_error_domain()
        : utils::error_domain(utils::kSceneErrorDomainId)
    {}

    [[nodiscard]] constexpr auto name() const -> std::string_view override
    {
        return "Scene";
    }

    [[nodiscard]] constexpr auto message(code_type t_code) const -> std::string_view override
    {
        constexpr std::array<std::string_view, 6> kMessages{
            "There is no current scene to save.",
            "The scene has no registered save path.",
            "Could not serialize the scene to YAML.",
            "Could not open the temporary scene file.",
            "Could not write the scene file.",
            "Could not replace the destination scene file.",
        };
        return kMessages[static_cast<std::size_t>(t_code)];
    }
};

inline constexpr scene_error_domain kSceneErrorDomain;

constexpr auto make_error_code(scene_errc t_error) -> utils::error_code
{
    return utils::error_code{static_cast<utils::error_domain::code_type>(t_error), kSceneErrorDomain};
}
}// namespace polos::scene

#endif// POLOS_SCENE_SCENE_ERROR_DOMAIN_HPP
