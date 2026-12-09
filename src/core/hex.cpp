#include "core/hex.hpp"

namespace base64_tools {

std::string to_hex(std::span<const std::uint8_t> bytes) {
    static constexpr char digits[] = "0123456789abcdef";

    std::string result;
    result.reserve(bytes.size() * 2);

    for (const std::uint8_t value : bytes) {
        result.push_back(digits[(value >> 4U) & 0x0FU]);
        result.push_back(digits[value & 0x0FU]);
    }

    return result;
}

}  // namespace base64_tools
