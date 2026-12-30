///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_UTILS_UTILS_ERROR_DOMAIN_HPP
#define POLOS_UTILS_UTILS_ERROR_DOMAIN_HPP

#include "polos/utils/error_code.hpp"
#include "polos/utils/error_domain.hpp"

#include <array>
#include <cstddef>
#include <string_view>

namespace polos::utils
{
// TODO(sorbatdev): Auto generate error codes and messages from a JSON or XML file
enum class utils_errc : utils::error_domain::code_type
{
    kValueNotFoundInMap,

    kUtilsErrcCount,
};

class utils_error_domain : public utils::error_domain
{
public:
    using errc = utils_errc;

    constexpr utils_error_domain()
        : polos::utils::error_domain(polos::utils::kUtilsErrorDomainId),
          m_messages({"Cannot find value in Constexpr Map!"})
    {}

    virtual ~utils_error_domain() = default;

    [[nodiscard]] constexpr auto name() const -> std::string_view override
    {
        return "Utils";
    }

    [[nodiscard]] constexpr auto message(code_type t_code) const -> std::string_view override
    {
        return m_messages[static_cast<std::size_t>(t_code)];
    }
private:
    std::array<std::string_view const, static_cast<std::size_t>(utils_errc::kUtilsErrcCount)> const m_messages;
};

namespace internal
{

constexpr utils_error_domain kErrorDomain;

}// namespace internal

constexpr utils::error_code make_error_code(utils_error_domain::errc t_err)
{
    return utils::error_code{static_cast<utils::error_domain::code_type>(t_err), internal::kErrorDomain};
}
}// namespace polos::utils

#endif// POLOS_UTILS_UTILS_ERROR_DOMAIN_HPP
