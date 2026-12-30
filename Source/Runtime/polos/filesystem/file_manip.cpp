///
/// Copyright (c) 2025 Kayra Urfali
/// Permission is hereby granted under the MIT License - see LICENSE for details.
///

#include "polos/filesystem/file_manip.hpp"

#include "polos/filesystem/filesystem_error_domain.hpp"
#include "polos/logging/log_macros.hpp"

#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace polos::fs
{

auto read_file(std::filesystem::path const& t_file_path) -> result<file>
{
    return read_file(t_file_path.filename().string(), t_file_path);
}

auto read_file(std::string_view const t_custom_name, std::filesystem::path const& t_file_path) -> result<file>
{
    std::string const file_name = t_file_path.filename().string();
    LogDebug("Reading file: {}", file_name);

    std::ifstream stream{t_file_path, std::ios::ate | std::ios::binary};

    if (!stream.is_open())
    {
        LogError("Could not open file: {}", file_name);
        return error_type{filesystem_errc::kFileWasNotFound};
    }

    if (stream.fail())
    {
        LogError("{}, File: {}", std::strerror(errno), file_name);// NOLINT
        return error_type{filesystem_errc::kFileOpenError};
    }
    LogDebug("File has been opened successfully.");

    std::size_t const size = static_cast<std::size_t>(stream.tellg());
    LogDebug("File size: {}", size);

    std::vector<std::byte> data{size};
    stream.seekg(0);
    stream.read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(size));// NOLINT
    LogDebug("Expected file read was {} bytes, got {} bytes", size, stream.gcount());

    return file{
        .uncompressed_size = size,
        .size              = size,
        .stem_name         = t_file_path.stem().string(),
        .custom_name       = std::string(t_custom_name),
        .path              = t_file_path,
        .data              = data,
    };
}

}// namespace polos::fs
