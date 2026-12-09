#include "core/file_io.hpp"

#include "temp_dir.hpp"

#include <boost/test/unit_test.hpp>

#include <filesystem>
#include <stdexcept>
#include <string>

namespace {

using base64_tools_test::TempDir;

}  // namespace

BOOST_AUTO_TEST_SUITE(file_io)

BOOST_AUTO_TEST_CASE(writes_and_reads_text_and_binary_content) {
    TempDir temp;
    const auto path = temp.path() / "data.bin";
    const std::string data{"a\0b\nc", 5};

    base64_tools::write_file_atomic(path, data, false);

    BOOST_TEST(base64_tools::read_file(path) == data);
    BOOST_TEST(std::filesystem::file_size(path) == data.size());
}

BOOST_AUTO_TEST_CASE(creates_missing_parent_directories) {
    TempDir temp;
    const auto path = temp.path() / "a" / "b" / "c.txt";

    base64_tools::write_file_atomic(path, "value", false);

    BOOST_TEST(std::filesystem::exists(path));
    BOOST_TEST(base64_tools::read_file(path) == "value");
}

BOOST_AUTO_TEST_CASE(refuses_to_overwrite_without_force) {
    TempDir temp;
    const auto path = temp.path() / "data.txt";

    base64_tools::write_file_atomic(path, "first", false);

    BOOST_CHECK_THROW(
        base64_tools::write_file_atomic(path, "second", false),
        std::runtime_error);
    BOOST_TEST(base64_tools::read_file(path) == "first");

    base64_tools::write_file_atomic(path, "second", true);
    BOOST_TEST(base64_tools::read_file(path) == "second");
}

BOOST_AUTO_TEST_CASE(rejects_a_directory_as_target) {
    TempDir temp;
    const auto path = temp.path() / "target";
    std::filesystem::create_directories(path);

    BOOST_CHECK_THROW(
        base64_tools::write_file_atomic(path, "value", true),
        std::runtime_error);
}

BOOST_AUTO_TEST_SUITE_END()
