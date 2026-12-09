#pragma once

#include <atomic>
#include <chrono>
#include <filesystem>
#include <string>
#include <system_error>

namespace base64_tools_test {

class TempDir {
public:
    TempDir() {
        static std::atomic<unsigned long long> counter{0};

        const auto stamp = std::chrono::steady_clock::now()
                               .time_since_epoch()
                               .count();
        path_ = std::filesystem::temp_directory_path() /
                ("base64_tools_test_" + std::to_string(stamp) + "_" +
                 std::to_string(counter.fetch_add(
                     1, std::memory_order_relaxed)));
        std::filesystem::create_directories(path_);
    }

    ~TempDir() {
        std::error_code error;
        std::filesystem::remove_all(path_, error);
    }

    TempDir(const TempDir&) = delete;
    TempDir& operator=(const TempDir&) = delete;

    const std::filesystem::path& path() const {
        return path_;
    }

private:
    std::filesystem::path path_;
};

}  // namespace base64_tools_test
