#include "core/output.hpp"

#include "core/hex.hpp"
#include "core/hexdump.hpp"

namespace base64_tools {

std::optional<OutputFormat> parse_output_format(std::string_view text) {
    if (text == "hex") {
        return OutputFormat::hex;
    }
    if (text == "dump") {
        return OutputFormat::dump;
    }
    if (text == "bin" || text == "binary") {
        return OutputFormat::binary;
    }
    return std::nullopt;
}

std::string output_extension(OutputFormat format) {
    switch (format) {
        case OutputFormat::hex:
            return ".hex";
        case OutputFormat::dump:
            return ".dump.txt";
        case OutputFormat::binary:
            return ".bin";
    }
    return ".hex";
}

std::string make_output_filename(
    const std::filesystem::path& input,
    OutputFormat format) {
    std::string stem = input.stem().string();
    if (stem.empty()) {
        stem = input.filename().string();
    }
    return stem + output_extension(format);
}

std::string render_output(
    std::span<const std::uint8_t> bytes,
    OutputFormat format) {
    switch (format) {
        case OutputFormat::hex:
            return to_hex(bytes);
        case OutputFormat::dump:
            return format_hexdump(bytes);
        case OutputFormat::binary:
            return std::string(bytes.begin(), bytes.end());
    }
    return {};
}

}  // namespace base64_tools
