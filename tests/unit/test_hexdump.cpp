#include "core/hex.hpp"
#include "core/hexdump.hpp"

#include <boost/test/unit_test.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace {

using Bytes = std::vector<std::uint8_t>;

}  // namespace

BOOST_AUTO_TEST_SUITE(hexdump)

BOOST_AUTO_TEST_CASE(hex_encoding_uses_lowercase) {
    BOOST_TEST(base64_tools::to_hex(Bytes{}) == "");
    BOOST_TEST(
        base64_tools::to_hex(Bytes{0x00, 0x0F, 0xA5, 0xFF}) ==
        "000fa5ff");
    BOOST_TEST(
        base64_tools::to_hex(Bytes{'H', 'e', 'l', 'l', 'o'}) ==
        "48656c6c6f");
}

BOOST_AUTO_TEST_CASE(empty_input_produces_no_dump) {
    BOOST_TEST(base64_tools::format_hexdump(Bytes{}).empty());
}

BOOST_AUTO_TEST_CASE(formats_one_line_with_ascii_column) {
    const std::string expected =
        "00000000  48 65 6c 6c 6f                                    "
        "|Hello|\n";

    BOOST_TEST(
        base64_tools::format_hexdump(Bytes{'H', 'e', 'l', 'l', 'o'}) ==
        expected);
}

BOOST_AUTO_TEST_CASE(splits_after_sixteen_bytes) {
    Bytes bytes;
    for (std::uint8_t value = 0; value < 17; ++value) {
        bytes.push_back(value);
    }

    const std::string expected =
        "00000000  00 01 02 03 04 05 06 07  08 09 0a 0b 0c 0d 0e 0f  "
        "|................|\n"
        "00000010  10                                                "
        "|.|\n";

    BOOST_TEST(base64_tools::format_hexdump(bytes) == expected);
}

BOOST_AUTO_TEST_CASE(escapes_non_printable_bytes) {
    const std::string expected =
        "00000000  1f 20 7e 7f                                       "
        "|. ~.|\n";

    BOOST_TEST(
        base64_tools::format_hexdump(
            Bytes{0x1F, 0x20, 0x7E, 0x7F}) == expected);
}

BOOST_AUTO_TEST_SUITE_END()
