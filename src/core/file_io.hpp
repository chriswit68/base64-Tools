#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace base64_tools {

std::string read_file(const std::filesystem::path& path);

void write_file_atomic(
    const std::filesystem::path& path,
    std::string_view data,
    bool force);

}  // namespace base64_tools
