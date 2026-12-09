#include "core/output.hpp"

#include <boost/test/unit_test.hpp>

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace {

using base64_tools::OutputFormat;
using base64_tools::output_extension;
using base64_tools::make_output_filename;
using base64_tools::parse_output_format;
using base64_tools::render_output;

}  // namespace

BOOST_AUTO_TEST_SUITE(output)

BOOST_AUTO_TEST_CASE(parses_format_names) {
    BOOST_CHECK(parse_output_format("hex") == OutputFormat::hex);
    BOOST_CHECK(parse_output_format("dump") == OutputFormat::dump);
    BOOST_CHECK(parse_output_format("bin") == OutputFormat::binary);
    BOOST_CHECK(parse_output_format("binary") == OutputFormat::binary);
    BOOST_TEST(!parse_output_format("json").has_value());
}

BOOST_AUTO_TEST_CASE(extensions_match_formats) {
    BOOST_TEST(output_extension(OutputFormat::hex) == ".hex");
    BOOST_TEST(output_extension(OutputFormat::dump) == ".dump.txt");
    BOOST_TEST(output_extension(OutputFormat::binary) == ".bin");
}

BOOST_AUTO_TEST_CASE(builds_output_names_from_stems) {
    BOOST_TEST(
        make_output_filename("report.b64", OutputFormat::hex) ==
        "report.hex");
    BOOST_TEST(
        make_output_filename("archive.tar.gz", OutputFormat::hex) ==
        "archive.tar.hex");
    BOOST_TEST(
        make_output_filename("report.b64", OutputFormat::dump) ==
        "report.dump.txt");
    BOOST_TEST(
        make_output_filename("report.b64", OutputFormat::binary) ==
        "report.bin");
    BOOST_TEST(
        make_output_filename("plain", OutputFormat::hex) ==
        "plain.hex");
}

BOOST_AUTO_TEST_CASE(renders_each_format) {
    const std::vector<std::uint8_t> bytes{'H', 'e', 'l', 'l', 'o'};

    BOOST_TEST(render_output(bytes, OutputFormat::hex) == "48656c6c6f");
    BOOST_TEST(
        render_output(bytes, OutputFormat::binary) == "Hello");
    BOOST_TEST(
        render_output(bytes, OutputFormat::dump) ==
        "00000000  48 65 6c 6c 6f                                    "
        "|Hello|\n");
}

BOOST_AUTO_TEST_SUITE_END()
