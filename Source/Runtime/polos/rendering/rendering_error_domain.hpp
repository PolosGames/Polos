///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#ifndef POLOS_RENDERING_RENDERING_ERROR_DOMAIN_HPP
#define POLOS_RENDERING_RENDERING_ERROR_DOMAIN_HPP

#include "polos/utils/error_code.hpp"
#include "polos/utils/error_domain.hpp"

#include <array>
#include <string_view>

namespace polos::rendering
{

// TODO(sorbatdev): Auto generate error codes and messages from a JSON or XML file
enum class rendering_errc : utils::error_domain::code_type
{
    kGenericError,
    kFailedFindPhysDevice,
    kNoAdequateQueueFamily,
    kFailedCreateDevice,
    kNoAdequateExtension,
    kNoAdequateSurface,
    kFailedCreateSwapchainImageViews,
    kFailedCreateCmdPool,
    kFailedCmdBufAlloc,
    kFailedCreateSemaphore,
    kFailedCreateFence,
    kFailedCreateCurrFrameAsTexture,
    kFailedCreateRenderPass,
    kFailedCreateColorTarget,
    kFailedCreateDepthTarget,

    kFailedCreateInstance,
    kFailedCreateShaderModule,
    kFailedCreateDefaultTexture,
    kFailedCreateGui,

    kRenderingErrcCount,
};

class rendering_error_domain : public utils::error_domain
{
public:
    using errc = rendering_errc;

    constexpr rendering_error_domain()
        : polos::utils::error_domain(polos::utils::kRenderingErrorDomainId),
          m_messages({
              "An error has occured in the render pipeline!",
              "No GPU supports Vulkan 1.3 with the required rendering features, extensions and queues.",
              "No adequate queue family found! Exiting...",
              "Failed to create device instance! Exiting...",
              "No adequate extensions found on GPU that are needed for this instance! Exiting...",
              "No adequate surface found! Exiting...",
              "Failed to create image views for the swap chain images! Exiting...",
              "Failed to create a command pool! Exiting...",
              "Failed to allocate command buffers from the command pool! Exiting...",
              "Failed to create a semaphore! Exiting...",
              "Failed to create in-flight fence! Exiting...",
              "Failed to create current frame as texture!",
              "Failed to create render pass for a pass object! Exiting...",
              "Failed to create Color Target for the frame! Exiting...",
              "Failed to create Depth Target for the frame! Exiting...",
              "Failed to create the Vulkan instance!",
              "Failed to load or create a shader module!",
              "Failed to create the default texture!",
              "Failed to initialize the GUI renderer!",
          })
    {}

    virtual ~rendering_error_domain() = default;

    [[nodiscard]] constexpr auto name() const -> std::string_view override
    {
        return "Rendering";
    }

    [[nodiscard]] constexpr auto message(code_type t_code) const -> std::string_view override
    {
        return m_messages[static_cast<std::size_t>(t_code)];
    }
private:
    std::array<std::string_view const, static_cast<std::size_t>(rendering_errc::kRenderingErrcCount)> const m_messages;
};

namespace internal
{

constexpr rendering_error_domain kErrorDomain;

}// namespace internal

constexpr utils::error_code make_error_code(rendering_error_domain::errc t_err)
{
    return utils::error_code{static_cast<utils::error_domain::code_type>(t_err), internal::kErrorDomain};
}

}// namespace polos::rendering

#endif// POLOS_RENDERING_RENDERING_ERROR_DOMAIN_HPP
