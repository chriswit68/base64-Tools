#pragma once

#include "core/base64.hpp"
#include "core/output.hpp"

#include <cstddef>
#include <filesystem>
#include <iosfwd>
#include <optional>
#include <string>
#include <vector>

namespace base64_tools {

struct BatchOptions {
    std::filesystem::path input_dir;
    std::optional<std::filesystem::path> output_dir;
    OutputFormat format = OutputFormat::hex;
    bool recursive = false;
    bool force = false;
    std::vector<std::string> extensions;
    Base64DecodeOptions decode{};
};

struct BatchSummary {
    std::size_t succeeded = 0;
    std::size_t failed = 0;
};

BatchSummary process_directory(
    const BatchOptions& options,
    std::ostream& errors);

}  // namespace base64_tools
