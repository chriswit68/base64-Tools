#pragma once

#include <cstdint>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace base64_tools {

enum class Base64Alphabet {
    standard,
    url_safe,
};

struct Base64DecodeOptions {
    Base64Alphabet alphabet = Base64Alphabet::standard;
    bool allow_missing_padding = true;
    bool strict = false;
};

class DecodeError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

std::vector<std::uint8_t> decode_base64(
    std::string_view input,
    const Base64DecodeOptions& options = {});

}  // namespace base64_tools
