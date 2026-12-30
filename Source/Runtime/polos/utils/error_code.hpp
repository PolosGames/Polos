///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_UTILS_ERROR_CODE_HPP
#define POLOS_UTILS_ERROR_CODE_HPP

#include "polos/utils/error_domain.hpp"

#include <expected>
#include <format>
#include <functional>
#include <string_view>
#include <type_traits>

namespace polos::utils
{

template<typename T>
concept has_make_error_code = requires { std::is_same_v<T, decltype(make_error_code(std::declval<T>()))>; };

///
/// @brief A wrapper for Enum-typed error codes
///
class error_code
{
public:
    using code_type = typename error_domain::code_type;

    ///
    /// @brief Constructs a ErrorCode with the given raw error code.
    /// If MakeError code is not defined inside the error domain file, this constructor is not used in overload resolution
    ///
    /// @tparam EnumT A raw enum-type value that contains the error code value
    ///         Requires MakeErrorCode to be present
    /// @param tCode An enum-typed error code that belongs to a specific domain.
    template<typename EnumT>
        requires(has_make_error_code<EnumT> && !std::is_same_v<EnumT, error_code>)
    constexpr explicit error_code(EnumT t_code)
        : error_code(make_error_code(t_code))
    {}

    constexpr explicit error_code(code_type t_code, error_domain const& t_domain)
        : m_code{t_code},
          m_domain{t_domain}
    {}

    ///
    /// @brief Return the raw error code enum.
    /// @return Raw error code value
    ///
    [[nodiscard]] constexpr auto code() const -> code_type
    {
        return m_code;
    }

    ///
    /// @brief Return the domain that this ErrorCode object belongs to.
    /// @return ErrorDomain.
    ///
    [[nodiscard]] constexpr auto domain() const -> error_domain const&
    {
        return m_domain.get();
    }

    ///
    /// @brief Return the message for this error code, that is determined by the ErrorDomain
    /// @return Error message asssociated with this error code.
    ///
    [[nodiscard]] constexpr auto message() const -> std::string_view
    {
        return domain().message(code());
    }

    ///
    /// @brief Return the message for this error code, that is determined by the ErrorDomain
    /// @return Error message asssociated with this error code.
    ///
    [[nodiscard]] constexpr explicit operator std::string_view() const
    {
        return message();
    }
private:
    code_type                                  m_code;
    std::reference_wrapper<error_domain const> m_domain;
};

constexpr bool operator==(error_code const& t_lhs, error_code const& t_rhs)
{
    return (t_lhs.domain() == t_rhs.domain()) && (t_lhs.code() == t_rhs.code());
}

constexpr bool operator!=(error_code const& t_lhs, error_code const& t_rhs)
{
    return !operator==(t_lhs, t_rhs);
}

}// namespace polos::utils

template<>
struct std::formatter<polos::utils::error_code> : std::formatter<std::string_view>
{
    auto format(polos::utils::error_code const& t_error, std::format_context& t_ctx) const
    {
        return std::formatter<std::string_view>::format(t_error.message(), t_ctx);
    }
};

namespace polos
{

/// @brief Fallible return values without an unambiguous failure sentinel, including void.
/// Use plain return types for nullable pointers, handles, and indices with a reserved invalid value.
/// Operations with one failure condition use bool instead of Result<void>.
template<typename ExpectedT, typename Unexpected = utils::error_code>
using result = std::expected<ExpectedT, Unexpected>;

/// @brief Helper alias for returning std::unexpected.
using error_type = std::unexpected<utils::error_code>;

}// namespace polos

#endif// POLOS_UTILS_ERROR_CODE_HPP
