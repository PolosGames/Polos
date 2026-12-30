///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_FILESYSTEM_FILESYSTEM_ERROR_DOMAIN_HPP
#define POLOS_FILESYSTEM_FILESYSTEM_ERROR_DOMAIN_HPP

#include "polos/utils/error_code.hpp"
#include "polos/utils/error_domain.hpp"

#include <array>

namespace polos::fs
{

enum class filesystem_errc : utils::error_domain::code_type
{
    kFileWasNotFound,
    kFileOpenError,

    kFilesystemErrcCount,
};

class filesystem_error_domain : public utils::error_domain
{
public:
    using errc = filesystem_errc;

    constexpr filesystem_error_domain()
        : polos::utils::error_domain(polos::utils::kFilesystemErrorDomainId),
          m_messages({
              "Could not open file.",
              "Error when opening the file!",
          })
    {}

    virtual ~filesystem_error_domain() = default;

    [[nodiscard]] constexpr auto name() const -> std::string_view override
    {
        return "Filesystem";
    }

    [[nodiscard]] constexpr auto message(code_type t_code) const -> std::string_view override
    {
        return m_messages[static_cast<std::size_t>(t_code)];
    }
private:
    std::array<std::string_view const, static_cast<std::size_t>(filesystem_errc::kFilesystemErrcCount)> const m_messages;
};

namespace internal
{

constexpr filesystem_error_domain kErrorDomain;

}// namespace internal

constexpr auto make_error_code(filesystem_error_domain::errc t_err) -> utils::error_code
{
    return utils::error_code{static_cast<utils::error_domain::code_type>(t_err), internal::kErrorDomain};
}

}// namespace polos::fs

#endif// POLOS_FILESYSTEM_FILESYSTEM_ERROR_DOMAIN_HPP
