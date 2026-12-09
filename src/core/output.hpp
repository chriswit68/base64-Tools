#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace base64_tools {

enum class OutputFormat {
    hex,
    dump,
    binary,
};

std::optional<OutputFormat> parse_output_format(std::string_view text);
std::string output_extension(OutputFormat format);
std::string make_output_filename(
    const std::filesystem::path& input,
    OutputFormat format);
std::string render_output(
    std::span<const std::uint8_t> bytes,
    OutputFormat format);

}  // namespace base64_tools
