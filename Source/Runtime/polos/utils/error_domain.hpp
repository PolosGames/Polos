///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_UTILS_ERROR_DOMAIN_HPP
#define POLOS_UTILS_ERROR_DOMAIN_HPP

#include <cstdint>
#include <string_view>

namespace polos::utils
{

inline constexpr std::uint8_t const kFilesystemErrorDomainId{0x03U};
inline constexpr std::uint8_t const kRenderingErrorDomainId{0x05U};
inline constexpr std::uint8_t const kResourceErrorDomainId{0x06U};
inline constexpr std::uint8_t const kUtilsErrorDomainId{0x07U};
inline constexpr std::uint8_t const kSceneErrorDomainId{0x08U};

///
/// @brief A class representing a domain's all error values and their related messages.
/// This class also controls creation of error-codes that are related to a domain's (Engine component) error enums.
/// This class also must be inherited for each domain that is intended to be created. Each domain has a pre-defined
/// domain-id which should be consumed when initializing this base class.
class error_domain
{
public:
    /// @brief Domain specific id type.
    using id_type = std::uint8_t;

    /// @brief Underlying type for all error codes belonging to a domain
    using code_type = std::uint8_t;

    error_domain(error_domain const&) = delete;
    error_domain(error_domain&&)      = delete;

    error_domain& operator=(error_domain const&) = delete;
    error_domain& operator=(error_domain&&)      = delete;

    ///
    /// @brief Returns the name of the error domain
    /// @return Name of error domain in a null-terminated string.
    ///
    [[nodiscard]] virtual auto name() const -> std::string_view = 0;

    ///
    /// @brief Determines and returns the message that is corresponding to the error-code given.
    /// @return Name of error domain in a null-terminated string.
    ///
    [[nodiscard]] virtual auto message(code_type t_code) const -> std::string_view = 0;

    ///
    /// @brief Returns the pre-determined id for this domain
    /// @return Id for this domain
    ///
    [[nodiscard]] constexpr id_type id() const
    {
        return m_id;
    }
protected:
    constexpr explicit error_domain(id_type t_id)
        : m_id{t_id}
    {}

    ~error_domain() = default;
private:
    id_type const m_id;
};

constexpr auto operator==(error_domain const& t_lhs, error_domain const& t_rhs) -> bool
{
    return t_lhs.id() == t_rhs.id();
}

constexpr auto operator!=(error_domain const& t_lhs, error_domain const& t_rhs) -> bool
{
    return !operator==(t_lhs, t_rhs);
}

}// namespace polos::utils

#endif// POLOS_UTILS_ERROR_DOMAIN_HPP
