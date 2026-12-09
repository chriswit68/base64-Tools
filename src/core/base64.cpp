#include "core/base64.hpp"

#include <string>

namespace base64_tools {
namespace {

bool is_ascii_whitespace(unsigned char value) {
    return value == ' ' || value == '\t' || value == '\n' || value == '\r' ||
           value == '\v' || value == '\f';
}

int decode_character(unsigned char value, Base64Alphabet alphabet) {
    if (value >= 'A' && value <= 'Z') {
        return value - 'A';
    }
    if (value >= 'a' && value <= 'z') {
        return value - 'a' + 26;
    }
    if (value >= '0' && value <= '9') {
        return value - '0' + 52;
    }
    if (value == '+' || (alphabet == Base64Alphabet::url_safe && value == '-')) {
        return 62;
    }
    if (value == '/' || (alphabet == Base64Alphabet::url_safe && value == '_')) {
        return 63;
    }
    return -1;
}

std::string remove_whitespace(std::string_view input) {
    std::string cleaned;
    cleaned.reserve(input.size());
    for (const unsigned char value : input) {
        if (!is_ascii_whitespace(value)) {
            cleaned.push_back(static_cast<char>(value));
        }
    }
    return cleaned;
}

}  // namespace

std::vector<std::uint8_t> decode_base64(
    std::string_view input,
    const Base64DecodeOptions& options) {
    const std::string cleaned = remove_whitespace(input);
    if (cleaned.empty()) {
        return {};
    }

    const std::size_t first_padding = cleaned.find('=');
    std::size_t data_length = cleaned.size();
    std::size_t padding = 0;

    if (first_padding != std::string::npos) {
        data_length = first_padding;
        padding = cleaned.size() - first_padding;

        if (padding > 2) {
            throw DecodeError("invalid base64 padding");
        }
        if (cleaned.find_first_not_of('=', first_padding) != std::string::npos) {
            throw DecodeError("base64 padding must appear only at the end");
        }
        if (cleaned.size() % 4 != 0) {
            throw DecodeError("padded base64 length must be a multiple of four");
        }
    }

    if (data_length % 4 == 1) {
        throw DecodeError("invalid base64 length");
    }

    const std::size_t expected_padding = (4 - (data_length % 4)) % 4;

    if (options.strict) {
        if (padding != expected_padding) {
            throw DecodeError("base64 padding is missing or incorrect");
        }
    } else if (!options.allow_missing_padding) {
        if (padding != expected_padding) {
            throw DecodeError("base64 padding is missing or incorrect");
        }
    }

    std::vector<std::uint8_t> output;
    output.reserve((data_length * 3) / 4 + 2);

    std::uint32_t buffer = 0;
    int bits = 0;

    for (std::size_t index = 0; index < data_length; ++index) {
        const int value = decode_character(
            static_cast<unsigned char>(cleaned[index]), options.alphabet);
        if (value < 0) {
            throw DecodeError(
                "invalid base64 character at position " + std::to_string(index));
        }

        buffer = (buffer << 6U) | static_cast<std::uint32_t>(value);
        bits += 6;

        if (bits >= 8) {
            bits -= 8;
            output.push_back(static_cast<std::uint8_t>((buffer >> bits) & 0xFFU));
        }
    }

    if (options.strict && bits > 0) {
        const std::uint32_t mask = (1U << bits) - 1U;
        if ((buffer & mask) != 0) {
            throw DecodeError("non-canonical base64 trailing bits");
        }
    }

    return output;
}

}  // namespace base64_tools
