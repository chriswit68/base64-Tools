#include "core/file_io.hpp"

#include <atomic>
#include <chrono>
#include <fstream>
#include <stdexcept>
#include <system_error>

namespace base64_tools {
namespace {

std::filesystem::path make_temporary_path(
    const std::filesystem::path& target) {
    static std::atomic<unsigned long long> counter{0};

    const auto parent =
        target.has_parent_path() ? target.parent_path()
                                 : std::filesystem::path(".");
    const auto stamp = std::chrono::steady_clock::now()
                           .time_since_epoch()
                           .count();

    for (unsigned int attempt = 0; attempt < 100; ++attempt) {
        const auto suffix =
            ".tmp." + std::to_string(stamp) + "." +
            std::to_string(counter.fetch_add(1, std::memory_order_relaxed));
        const auto candidate =
            parent / (target.filename().string() + suffix);
        if (!std::filesystem::exists(candidate)) {
            return candidate;
        }
    }

    throw std::runtime_error(
        "could not create a unique temporary file next to " +
        target.string());
}

}  // namespace

std::string read_file(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw std::runtime_error(
            "cannot open '" + path.string() + "' for reading");
    }

    input.seekg(0, std::ios::end);
    const std::streamoff size = input.tellg();
    if (size < 0) {
        throw std::runtime_error(
            "cannot determine the size of '" + path.string() + "'");
    }
    input.seekg(0, std::ios::beg);

    std::string data(static_cast<std::size_t>(size), '\0');
    if (!data.empty() &&
        !input.read(data.data(), static_cast<std::streamsize>(data.size()))) {
        throw std::runtime_error(
            "cannot read '" + path.string() + "'");
    }

    return data;
}

void write_file_atomic(
    const std::filesystem::path& path,
    std::string_view data,
    bool force) {
    if (path.empty()) {
        throw std::runtime_error("output path is empty");
    }

    const auto parent =
        path.has_parent_path() ? path.parent_path()
                               : std::filesystem::path(".");
    if (std::filesystem::exists(parent)) {
        if (!std::filesystem::is_directory(parent)) {
            throw std::runtime_error(
                "'" + parent.string() + "' is not a directory");
        }
    } else {
        std::filesystem::create_directories(parent);
    }

    if (std::filesystem::is_directory(path)) {
        throw std::runtime_error(
            "'" + path.string() + "' is a directory");
    }
    if (!force && std::filesystem::exists(path)) {
        throw std::runtime_error(
            "refusing to overwrite '" + path.string() +
            "' (use --force)");
    }

    const auto temporary = make_temporary_path(path);

    try {
        std::ofstream output(
            temporary,
            std::ios::binary | std::ios::trunc);
        if (!output) {
            throw std::runtime_error(
                "cannot open temporary file '" + temporary.string() + "'");
        }

        output.write(
            data.data(),
            static_cast<std::streamsize>(data.size()));
        output.close();
        if (!output) {
            throw std::runtime_error(
                "cannot write temporary file '" + temporary.string() + "'");
        }

        if (!force && std::filesystem::exists(path)) {
            throw std::runtime_error(
                "refusing to overwrite '" + path.string() +
                "' (use --force)");
        }

        std::filesystem::rename(temporary, path);
    } catch (...) {
        std::error_code error;
        std::filesystem::remove(temporary, error);
        throw;
    }
}

}  // namespace base64_tools
