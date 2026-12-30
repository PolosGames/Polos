///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RESOURCE_RESOURCE_ERROR_DOMAIN_HPP
#define POLOS_RESOURCE_RESOURCE_ERROR_DOMAIN_HPP

#include "polos/utils/error_code.hpp"
#include "polos/utils/error_domain.hpp"

#include <array>
#include <string_view>

namespace polos::resource
{

// TODO(sorbatdev): Auto generate error codes and messages from a JSON or XML file
enum class resource_errc : utils::error_domain::code_type
{
    kGenericError,
    kFailedLoadModel,
    kPathTooLong,
    kInvalidGltfBufferIndex,
    kInvalidGltfBufferRange,
    kInvalidGltfAccessorIndex,
    kInvalidGltfBufferViewIndex,
    kUnsupportedGltfSparseAccessor,
    kUnsupportedGltfAccessorType,
    kUnsupportedGltfComponentType,
    kInvalidGltfMaterialIndex,

    kResourceErrcCount,
};

class resource_error_domain : public utils::error_domain
{
public:
    using errc = resource_errc;

    constexpr resource_error_domain()
        : polos::utils::error_domain(polos::utils::kResourceErrorDomainId),
          m_messages({
              "An error occurred while loading a resource.",
              "Failed to load model.",
              "Resource path exceeds the loader's supported length.",
              "glTF buffer view references an invalid buffer index.",
              "glTF buffer view extends beyond its buffer's data.",
              "glTF primitive references an invalid accessor index.",
              "glTF accessor references a missing or invalid buffer view.",
              "Sparse glTF accessors are not supported.",
              "glTF accessor type is not supported.",
              "glTF accessor component type is not supported.",
              "glTF primitive references an invalid material index.",
          })
    {}

    virtual ~resource_error_domain() = default;

    [[nodiscard]] constexpr auto name() const -> std::string_view override
    {
        return "Resource";
    }

    [[nodiscard]] constexpr auto message(code_type t_code) const -> std::string_view override
    {
        return m_messages[static_cast<std::size_t>(t_code)];
    }
private:
    std::array<std::string_view const, static_cast<std::size_t>(resource_errc::kResourceErrcCount)> const m_messages;
};

namespace internal
{

constexpr resource_error_domain kErrorDomain;

}// namespace internal

constexpr utils::error_code make_error_code(resource_error_domain::errc t_err)
{
    return utils::error_code{static_cast<utils::error_domain::code_type>(t_err), internal::kErrorDomain};
}

}// namespace polos::resource

#endif// POLOS_RESOURCE_RESOURCE_ERROR_DOMAIN_HPP
