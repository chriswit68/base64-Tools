#include "core/base64.hpp"

#include <boost/test/unit_test.hpp>

#include <cstdint>
#include <string_view>
#include <vector>

namespace {

using base64_tools::Base64Alphabet;
using base64_tools::Base64DecodeOptions;
using base64_tools::DecodeError;
using Bytes = std::vector<std::uint8_t>;

void expect(
    std::string_view input,
    const Bytes& expected,
    Base64DecodeOptions options = {}) {
    BOOST_TEST(base64_tools::decode_base64(input, options) == expected);
}

}  // namespace

BOOST_AUTO_TEST_SUITE(base64)

BOOST_AUTO_TEST_CASE(rfc4648_vectors) {
    expect("", {});
    expect("Zg==", {'f'});
    expect("Zm8=", {'f', 'o'});
    expect("Zm9v", {'f', 'o', 'o'});
    expect("Zm9vYg==", {'f', 'o', 'o', 'b'});
    expect("Zm9vYmE=", {'f', 'o', 'o', 'b', 'a'});
    expect("Zm9vYmFy", {'f', 'o', 'o', 'b', 'a', 'r'});
}

BOOST_AUTO_TEST_CASE(ignores_ascii_whitespace) {
    expect(" Z m 9 v \n", {'f', 'o', 'o'});
    expect("\tZm9v\r\nYmFy\v\f", {'f', 'o', 'o', 'b', 'a', 'r'});
}

BOOST_AUTO_TEST_CASE(accepts_missing_padding_by_default) {
    expect("Zg", {'f'});
    expect("Zm8", {'f', 'o'});
    expect("Zm9vYg", {'f', 'o', 'o', 'b'});
}

BOOST_AUTO_TEST_CASE(rejects_bad_input) {
    BOOST_CHECK_THROW(
        base64_tools::decode_base64("A"), DecodeError);
    BOOST_CHECK_THROW(
        base64_tools::decode_base64("Zg="), DecodeError);
    BOOST_CHECK_THROW(
        base64_tools::decode_base64("Zg==="), DecodeError);
    BOOST_CHECK_THROW(
        base64_tools::decode_base64("Zm9v!"), DecodeError);
    BOOST_CHECK_THROW(
        base64_tools::decode_base64("Zm9v=YmFy"), DecodeError);
}

BOOST_AUTO_TEST_CASE(strict_mode_requires_canonical_input) {
    Base64DecodeOptions strict;
    strict.strict = true;
    strict.allow_missing_padding = false;

    expect("Zg==", {'f'}, strict);
    expect("Zm8=", {'f', 'o'}, strict);

    BOOST_CHECK_THROW(
        base64_tools::decode_base64("Zg", strict), DecodeError);
    BOOST_CHECK_THROW(
        base64_tools::decode_base64("Zh==", strict), DecodeError);
    BOOST_CHECK_THROW(
        base64_tools::decode_base64("Zm9vYg", strict), DecodeError);
}

BOOST_AUTO_TEST_CASE(non_canonical_trailing_bits_are_tolerated_by_default) {
    expect("Zh==", {'f'});
}

BOOST_AUTO_TEST_CASE(url_safe_alphabet) {
    Base64DecodeOptions options;
    options.alphabet = Base64Alphabet::url_safe;

    expect("-_8=", {0xFB, 0xFF}, options);
    expect("+/8=", {0xFB, 0xFF}, options);

    Base64DecodeOptions standard;
    BOOST_CHECK_THROW(
        base64_tools::decode_base64("-_8=", standard), DecodeError);
}

BOOST_AUTO_TEST_CASE(empty_input_produces_empty_output) {
    expect("", {});
    expect(" \t\r\n", {});
}

BOOST_AUTO_TEST_SUITE_END()
