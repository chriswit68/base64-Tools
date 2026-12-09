#pragma once

#include <cstdint>
#include <span>
#include <string>

namespace base64_tools {

std::string to_hex(std::span<const std::uint8_t> bytes);

}  // namespace base64_tools
