#include "core/batch.hpp"
#include "core/file_io.hpp"

#include "temp_dir.hpp"

#include <boost/test/unit_test.hpp>

#include <filesystem>
#include <sstream>
#include <string>

namespace {

using base64_tools::BatchOptions;
using base64_tools::OutputFormat;
using base64_tools_test::TempDir;

void write_text(
    const std::filesystem::path& path,
    const std::string& content) {
    base64_tools::write_file_atomic(path, content, true);
}

}  // namespace

BOOST_AUTO_TEST_SUITE(batch)

BOOST_AUTO_TEST_CASE(decodes_files_next_to_their_sources) {
    TempDir temp;
    const auto input = temp.path() / "input";
    std::filesystem::create_directories(input);

    write_text(input / "a.b64", "SGVsbG8=");
    write_text(input / "b.b64", "V29ybGQ=");
    write_text(input / "old.hex", "keep");
    write_text(input / ".hidden.b64", "SGVsbG8=");

    BatchOptions options;
    options.input_dir = input;

    std::ostringstream errors;
    const auto summary =
        base64_tools::process_directory(options, errors);

    BOOST_TEST(summary.succeeded == 2);
    BOOST_TEST(summary.failed == 0);
    BOOST_TEST(errors.str().empty());
    BOOST_TEST(base64_tools::read_file(input / "a.hex") == "48656c6c6f");
    BOOST_TEST(base64_tools::read_file(input / "b.hex") == "576f726c64");
    BOOST_TEST(base64_tools::read_file(input / "old.hex") == "keep");
    BOOST_TEST(!std::filesystem::exists(input / ".hidden.hex"));
}

BOOST_AUTO_TEST_CASE(writes_binary_output) {
    TempDir temp;
    const auto input = temp.path() / "input";
    std::filesystem::create_directories(input);
    write_text(input / "hello.b64", "SGVsbG8=");

    BatchOptions options;
    options.input_dir = input;
    options.format = OutputFormat::binary;

    std::ostringstream errors;
    const auto summary =
        base64_tools::process_directory(options, errors);

    BOOST_TEST(summary.succeeded == 1);
    BOOST_TEST(summary.failed == 0);
    BOOST_TEST(base64_tools::read_file(input / "hello.bin") == "Hello");
}

BOOST_AUTO_TEST_CASE(writes_into_output_directory) {
    TempDir temp;
    const auto input = temp.path() / "input";
    const auto output = temp.path() / "output";
    std::filesystem::create_directories(input);
    write_text(input / "hello.b64", "SGVsbG8=");

    BatchOptions options;
    options.input_dir = input;
    options.output_dir = output;

    std::ostringstream errors;
    const auto summary =
        base64_tools::process_directory(options, errors);

    BOOST_TEST(summary.succeeded == 1);
    BOOST_TEST(base64_tools::read_file(output / "hello.hex") ==
               "48656c6c6f");
    BOOST_TEST(
        !std::filesystem::exists(input / "hello.hex"));
}

BOOST_AUTO_TEST_CASE(recursion_preserves_relative_directories) {
    TempDir temp;
    const auto input = temp.path() / "input";
    const auto output = temp.path() / "output";
    std::filesystem::create_directories(input / "sub");
    write_text(input / "a.b64", "SGVsbG8=");
    write_text(input / "sub" / "b.b64", "V29ybGQ=");

    BatchOptions options;
    options.input_dir = input;
    options.output_dir = output;
    options.recursive = true;

    std::ostringstream errors;
    const auto summary =
        base64_tools::process_directory(options, errors);

    BOOST_TEST(summary.succeeded == 2);
    BOOST_TEST(base64_tools::read_file(output / "a.hex") ==
               "48656c6c6f");
    BOOST_TEST(base64_tools::read_file(output / "sub" / "b.hex") ==
               "576f726c64");
}

BOOST_AUTO_TEST_CASE(without_recursion_subdirectories_are_skipped) {
    TempDir temp;
    const auto input = temp.path() / "input";
    std::filesystem::create_directories(input / "sub");
    write_text(input / "sub" / "b.b64", "V29ybGQ=");

    BatchOptions options;
    options.input_dir = input;

    std::ostringstream errors;
    const auto summary =
        base64_tools::process_directory(options, errors);

    BOOST_TEST(summary.succeeded == 0);
    BOOST_TEST(summary.failed == 0);
    BOOST_TEST(!std::filesystem::exists(input / "sub" / "b.hex"));
}

BOOST_AUTO_TEST_CASE(existing_outputs_require_force) {
    TempDir temp;
    const auto input = temp.path() / "input";
    std::filesystem::create_directories(input);
    write_text(input / "a.b64", "SGVsbG8=");
    write_text(input / "b.b64", "V29ybGQ=");
    write_text(input / "a.hex", "keep");

    BatchOptions options;
    options.input_dir = input;

    std::ostringstream errors;
    auto summary = base64_tools::process_directory(options, errors);

    BOOST_TEST(summary.succeeded == 1);
    BOOST_TEST(summary.failed == 1);
    BOOST_TEST(base64_tools::read_file(input / "a.hex") == "keep");
    BOOST_TEST(base64_tools::read_file(input / "b.hex") == "576f726c64");
    BOOST_TEST(errors.str().find("a.b64") != std::string::npos);

    options.force = true;
    std::ostringstream forced_errors;
    summary = base64_tools::process_directory(options, forced_errors);

    BOOST_TEST(summary.succeeded == 2);
    BOOST_TEST(summary.failed == 0);
    BOOST_TEST(base64_tools::read_file(input / "a.hex") == "48656c6c6f");
}

BOOST_AUTO_TEST_CASE(continues_after_a_bad_file) {
    TempDir temp;
    const auto input = temp.path() / "input";
    std::filesystem::create_directories(input);
    write_text(input / "good.b64", "SGVsbG8=");
    write_text(input / "bad.b64", "!!!");

    BatchOptions options;
    options.input_dir = input;

    std::ostringstream errors;
    const auto summary =
        base64_tools::process_directory(options, errors);

    BOOST_TEST(summary.succeeded == 1);
    BOOST_TEST(summary.failed == 1);
    BOOST_TEST(std::filesystem::exists(input / "good.hex"));
    BOOST_TEST(errors.str().find("bad.b64") != std::string::npos);
}

BOOST_AUTO_TEST_CASE(skips_an_output_directory_inside_the_input) {
    TempDir temp;
    const auto input = temp.path() / "input";
    const auto output = input / "decoded";
    std::filesystem::create_directories(input);
    write_text(input / "a.b64", "SGVsbG8=");

    BatchOptions options;
    options.input_dir = input;
    options.output_dir = output;
    options.recursive = true;

    std::ostringstream errors;
    const auto summary =
        base64_tools::process_directory(options, errors);

    BOOST_TEST(summary.succeeded == 1);
    BOOST_TEST(summary.failed == 0);
    BOOST_TEST(errors.str().empty());
    BOOST_TEST(base64_tools::read_file(output / "a.hex") ==
               "48656c6c6f");
    BOOST_TEST(!std::filesystem::exists(output / "decoded"));
}

BOOST_AUTO_TEST_CASE(filters_by_extension) {
    TempDir temp;
    const auto input = temp.path() / "input";
    std::filesystem::create_directories(input);
    write_text(input / "data.b64", "SGVsbG8=");
    write_text(input / "data.txt", "V29ybGQ=");

    BatchOptions options;
    options.input_dir = input;
    options.extensions = {".txt"};

    std::ostringstream errors;
    const auto summary =
        base64_tools::process_directory(options, errors);

    BOOST_TEST(summary.succeeded == 1);
    BOOST_TEST(summary.failed == 0);
    BOOST_TEST(base64_tools::read_file(input / "data.hex") == "576f726c64");
}

BOOST_AUTO_TEST_CASE(rejects_missing_input_directory) {
    TempDir temp;
    BatchOptions options;
    options.input_dir = temp.path() / "missing";

    std::ostringstream errors;
    BOOST_CHECK_THROW(
        base64_tools::process_directory(options, errors),
        std::runtime_error);
}

BOOST_AUTO_TEST_SUITE_END()
