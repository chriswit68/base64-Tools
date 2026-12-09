#include "core/hexdump.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <system_error>

namespace base64_tools {
namespace {

void append_byte(std::string& output, std::uint8_t value) {
    static constexpr char digits[] = "0123456789abcdef";
    output.push_back(digits[(value >> 4U) & 0x0FU]);
    output.push_back(digits[value & 0x0FU]);
}

}  // namespace

std::string format_hexdump(std::span<const std::uint8_t> bytes) {
    std::string result;

    for (std::size_t offset = 0; offset < bytes.size(); offset += 16) {
        std::array<char, 2 * sizeof(std::size_t)> offset_buffer{};
        const auto conversion = std::to_chars(
            offset_buffer.data(),
            offset_buffer.data() + offset_buffer.size(),
            offset,
            16);
        const auto offset_length = static_cast<std::size_t>(
            conversion.ptr - offset_buffer.data());

        if (offset_length < 8) {
            result.append(8 - offset_length, '0');
        }
        result.append(offset_buffer.data(), offset_length);
        result.append("  ");

        const std::size_t line_length =
            std::min<std::size_t>(16, bytes.size() - offset);

        for (std::size_t index = 0; index < 16; ++index) {
            if (index < line_length) {
                append_byte(result, bytes[offset + index]);
            } else {
                result.append("  ");
            }
            result.push_back(' ');
            if (index == 7) {
                result.push_back(' ');
            }
        }

        result.append(" |");
        for (std::size_t index = 0; index < line_length; ++index) {
            const std::uint8_t value = bytes[offset + index];
            result.push_back(
                value >= 0x20 && value <= 0x7E
                    ? static_cast<char>(value)
                    : '.');
        }
        result.append("|\n");
    }

    return result;
}

}  // namespace base64_tools
