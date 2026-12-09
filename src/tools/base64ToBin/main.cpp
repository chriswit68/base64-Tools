#include "core/base64.hpp"
#include "core/batch.hpp"
#include "core/file_io.hpp"
#include "core/output.hpp"

#include <boost/program_options.hpp>

#include <unistd.h>

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <iostream>
#include <iterator>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#ifndef BASE64_TOOLS_VERSION
#define BASE64_TOOLS_VERSION "0.0.0"
#endif

namespace po = boost::program_options;
namespace fs = std::filesystem;

using base64_tools::Base64Alphabet;
using base64_tools::Base64DecodeOptions;
using base64_tools::BatchOptions;
using base64_tools::OutputFormat;

namespace {

constexpr const char* kProgram = "base64ToBin";

class UsageError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

struct Settings {
    std::optional<std::string> string_input;
    std::optional<std::string> path_input;
    std::optional<std::string> output;
    std::optional<OutputFormat> format;
    std::vector<std::string> extensions;
    bool force = false;
    bool recursive = false;
    bool url_safe = false;
    bool strict = false;
    bool quiet = false;
};

std::string lowercase(std::string text) {
    std::transform(
        text.begin(),
        text.end(),
        text.begin(),
        [](unsigned char value) {
            return static_cast<char>(std::tolower(value));
        });
    return text;
}

std::string trim(std::string text) {
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return {};
    }
    const auto last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

std::vector<std::string> parse_extensions(std::string_view text) {
    std::vector<std::string> extensions;
    std::size_t start = 0;

    while (start <= text.size()) {
        const std::size_t comma = text.find(',', start);
        const std::size_t end =
            comma == std::string_view::npos ? text.size() : comma;

        std::string extension =
            trim(std::string(text.substr(start, end - start)));
        if (!extension.empty()) {
            if (extension.front() != '.') {
                extension.insert(extension.begin(), '.');
            }
            extensions.push_back(lowercase(std::move(extension)));
        }

        if (comma == std::string_view::npos) {
            break;
        }
        start = comma + 1;
    }

    if (extensions.empty()) {
        throw UsageError(
            "--ext requires at least one extension, e.g. .b64,.txt");
    }

    return extensions;
}

Base64DecodeOptions make_decode_options(const Settings& settings) {
    Base64DecodeOptions options;
    options.alphabet =
        settings.url_safe ? Base64Alphabet::url_safe
                          : Base64Alphabet::standard;
    options.strict = settings.strict;
    options.allow_missing_padding = !settings.strict;
    return options;
}

std::string read_stdin() {
    std::string data(
        std::istreambuf_iterator<char>(std::cin),
        std::istreambuf_iterator<char>());
    if (std::cin.bad()) {
        throw std::runtime_error("cannot read from stdin");
    }
    return data;
}

void write_stdout(const std::string& data, OutputFormat format) {
    if (format == OutputFormat::binary && ::isatty(STDOUT_FILENO)) {
        throw std::runtime_error(
            "refusing to write binary data to a terminal; "
            "use --output <file> or redirect stdout");
    }

    std::cout.write(
        data.data(),
        static_cast<std::streamsize>(data.size()));
    if (format == OutputFormat::hex) {
        std::cout.put('\n');
    }
    std::cout.flush();

    if (!std::cout) {
        throw std::runtime_error("cannot write to stdout");
    }
}

void write_output_file(
    const fs::path& path,
    const std::string& data,
    bool force,
    bool quiet) {
    if (fs::is_directory(path)) {
        throw UsageError(
            "output path '" + path.string() + "' is a directory");
    }

    base64_tools::write_file_atomic(path, data, force);

    if (!quiet) {
        std::cerr << "wrote " << path.string() << '\n';
    }
}

OutputFormat default_format(bool to_stdout) {
    return to_stdout ? OutputFormat::dump : OutputFormat::hex;
}

void emit_single(
    std::string_view encoded,
    const Settings& settings,
    const Base64DecodeOptions& decode_options) {
    const auto decoded =
        base64_tools::decode_base64(encoded, decode_options);

    const bool to_stdout = !settings.output.has_value();
    const OutputFormat format =
        settings.format.value_or(default_format(to_stdout));
    const std::string rendered =
        base64_tools::render_output(decoded, format);

    if (to_stdout) {
        write_stdout(rendered, format);
    } else {
        write_output_file(
            *settings.output,
            rendered,
            settings.force,
            settings.quiet);
    }
}

int process_directory_input(
    const fs::path& input,
    const Settings& settings,
    const Base64DecodeOptions& decode_options) {
    if (settings.output) {
        const fs::path output(*settings.output);
        if (fs::exists(output) && !fs::is_directory(output)) {
            throw UsageError(
                "output path '" + output.string() +
                "' must be a directory for directory input");
        }
    }

    BatchOptions options;
    options.input_dir = input;
    if (settings.output) {
        options.output_dir = fs::path(*settings.output);
    }
    options.format = settings.format.value_or(OutputFormat::hex);
    options.recursive = settings.recursive;
    options.force = settings.force;
    options.extensions = settings.extensions;
    options.decode = decode_options;

    const auto summary =
        base64_tools::process_directory(options, std::cerr);

    if (!settings.quiet) {
        std::cerr << "processed " << summary.succeeded << " file(s)";
        if (summary.failed > 0) {
            std::cerr << ", " << summary.failed << " failed";
        }
        std::cerr << '\n';
    }

    return summary.failed == 0 ? 0 : 1;
}

void print_help(const po::options_description& options) {
    std::cout
        << "Usage: " << kProgram << " [options]\n\n"
        << "Decode base64 from a string, a file, or a directory.\n"
        << "Console output defaults to a readable hexdump; file output\n"
        << "defaults to a continuous lowercase hex string.\n\n"
        << options
        << "\nFormats:\n"
        << "  hex     continuous lowercase hex string (default for files)\n"
        << "  dump    xxd-like hexdump with offset and ASCII column "
           "(default for stdout)\n"
        << "  bin     raw decoded bytes (default extension: .bin)\n"
        << "\nExamples:\n"
        << "  " << kProgram << " --string SGVsbG8=\n"
        << "  " << kProgram << " --input data.b64 --format bin "
           "--output data.bin\n"
        << "  " << kProgram << " --input ./encoded --output ./decoded\n";
}

po::options_description make_options(
    Settings& settings,
    bool& help,
    bool& version) {
    po::options_description options("Options");
    options.add_options()
        ("string,s", po::value<std::string>(), "Base64 string to decode")
        ("input,i", po::value<std::string>(),
         "Input file or directory ('-' reads stdin)")
        ("output,o", po::value<std::string>(),
         "Output file or directory")
        ("format,F", po::value<std::string>(),
         "Output format: hex, dump, or bin")
        ("ext", po::value<std::string>(),
         "Comma-separated extensions for directory input")
        ("force", po::bool_switch(&settings.force),
         "Overwrite existing output files")
        ("recursive,r", po::bool_switch(&settings.recursive),
         "Process directories recursively")
        ("url-safe", po::bool_switch(&settings.url_safe),
         "Accept the URL-safe base64 alphabet")
        ("strict", po::bool_switch(&settings.strict),
         "Require canonical padding and trailing bits")
        ("quiet,q", po::bool_switch(&settings.quiet),
         "Suppress status messages")
        ("help,h", po::bool_switch(&help), "Show this help")
        ("version", po::bool_switch(&version), "Show version");
    return options;
}

int run(int argc, char** argv) {
    Settings settings;
    bool help = false;
    bool version = false;
    const auto options = make_options(settings, help, version);

    po::variables_map variables;
    try {
        po::store(
            po::parse_command_line(argc, argv, options),
            variables);
        po::notify(variables);
    } catch (const po::error& error) {
        throw UsageError(error.what());
    }

    if (help) {
        print_help(options);
        return 0;
    }
    if (version) {
        std::cout << kProgram << ' ' << BASE64_TOOLS_VERSION << '\n';
        return 0;
    }

    if (variables.count("string") != 0) {
        settings.string_input =
            variables["string"].as<std::string>();
    }
    if (variables.count("input") != 0) {
        settings.path_input =
            variables["input"].as<std::string>();
    }
    if (variables.count("output") != 0) {
        settings.output = variables["output"].as<std::string>();
        if (settings.output->empty()) {
            throw UsageError("--output must not be empty");
        }
    }
    if (variables.count("format") != 0) {
        settings.format = base64_tools::parse_output_format(
            variables["format"].as<std::string>());
        if (!settings.format) {
            throw UsageError(
                "invalid --format; expected hex, dump, or bin");
        }
    }
    if (variables.count("ext") != 0) {
        settings.extensions = parse_extensions(
            variables["ext"].as<std::string>());
    }

    const bool has_string = settings.string_input.has_value();
    const bool has_input = settings.path_input.has_value();

    if (has_string == has_input) {
        throw UsageError(
            "specify exactly one of --string or --input");
    }

    const auto decode_options = make_decode_options(settings);

    if (has_string) {
        if (settings.recursive || !settings.extensions.empty()) {
            throw UsageError(
                "--recursive and --ext require a directory input");
        }
        emit_single(*settings.string_input, settings, decode_options);
        return 0;
    }

    const std::string input_name = *settings.path_input;
    if (input_name == "-") {
        if (settings.recursive || !settings.extensions.empty()) {
            throw UsageError(
                "--recursive and --ext require a directory input");
        }
        const std::string encoded = read_stdin();
        emit_single(encoded, settings, decode_options);
        return 0;
    }

    const fs::path input(input_name);
    std::error_code error;
    if (!fs::exists(input, error) || error) {
        throw std::runtime_error(
            "input '" + input.string() + "' does not exist");
    }

    if (fs::is_directory(input, error)) {
        return process_directory_input(
            input,
            settings,
            decode_options);
    }

    if (!fs::is_regular_file(input, error)) {
        throw std::runtime_error(
            "input '" + input.string() + "' is not a regular file");
    }

    if (settings.recursive || !settings.extensions.empty()) {
        throw UsageError(
            "--recursive and --ext require a directory input");
    }

    const std::string encoded = base64_tools::read_file(input);
    emit_single(encoded, settings, decode_options);
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    try {
        return run(argc, argv);
    } catch (const UsageError& error) {
        std::cerr << kProgram << ": " << error.what() << '\n'
                  << "Try '" << kProgram
                  << " --help' for more information.\n";
        return 2;
    } catch (const std::exception& error) {
        std::cerr << kProgram << ": " << error.what() << '\n';
        return 1;
    }
}
