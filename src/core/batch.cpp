#include "core/batch.hpp"

#include "core/file_io.hpp"

#include <algorithm>
#include <cctype>
#include <ostream>
#include <stdexcept>
#include <system_error>

namespace base64_tools {
namespace {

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

bool is_hidden(const std::filesystem::path& path) {
    const std::string name = path.filename().string();
    return name.size() > 1 && name.front() == '.';
}

bool is_generated_name(const std::filesystem::path& path) {
    const std::string name = lowercase(path.filename().string());
    return name.ends_with(".hex") || name.ends_with(".bin") ||
           name.ends_with(".dump.txt");
}

bool matches_extension(
    const std::filesystem::path& path,
    const std::vector<std::string>& extensions) {
    if (extensions.empty()) {
        return true;
    }

    const std::string extension =
        lowercase(path.extension().string());
    return std::find(
               extensions.begin(),
               extensions.end(),
               extension) != extensions.end();
}

}  // namespace

BatchSummary process_directory(
    const BatchOptions& options,
    std::ostream& errors) {
    std::error_code error;
    if (!std::filesystem::exists(options.input_dir, error) ||
        !std::filesystem::is_directory(options.input_dir, error)) {
        throw std::runtime_error(
            "'" + options.input_dir.string() +
            "' is not a directory");
    }

    std::filesystem::path output_root;
    if (options.output_dir) {
        output_root = *options.output_dir;
        std::filesystem::create_directories(output_root, error);
        if (error) {
            throw std::runtime_error(
                "cannot create output directory '" +
                output_root.string() + "': " + error.message());
        }
        if (!std::filesystem::is_directory(output_root, error)) {
            throw std::runtime_error(
                "'" + output_root.string() + "' is not a directory");
        }

        std::error_code canonical_error;
        const auto canonical =
            std::filesystem::weakly_canonical(output_root, canonical_error);
        if (!canonical_error) {
            output_root = canonical;
        } else {
            output_root = output_root.lexically_normal();
        }
    }

    BatchSummary summary;

    std::filesystem::recursive_directory_iterator iterator(
        options.input_dir,
        std::filesystem::directory_options::skip_permission_denied);
    const std::filesystem::recursive_directory_iterator end;

    for (; iterator != end; ++iterator) {
        const auto& entry = *iterator;

        if (entry.is_directory(error)) {
            bool skip = !options.recursive || is_hidden(entry.path());

            if (!skip && options.output_dir) {
                std::error_code canonical_error;
                const auto candidate = std::filesystem::weakly_canonical(
                    entry.path(), canonical_error);
                if (!canonical_error && candidate == output_root) {
                    skip = true;
                }
            }

            if (skip) {
                iterator.disable_recursion_pending();
            }
            continue;
        }

        if (!entry.is_regular_file(error) ||
            is_hidden(entry.path()) ||
            is_generated_name(entry.path()) ||
            !matches_extension(entry.path(), options.extensions)) {
            continue;
        }

        const auto relative =
            entry.path().lexically_relative(options.input_dir);
        const auto output_name =
            make_output_filename(entry.path(), options.format);
        const auto output_directory =
            options.output_dir
                ? (*options.output_dir / relative.parent_path())
                : entry.path().parent_path();
        const auto output_path = output_directory / output_name;

        if (output_path.lexically_normal() ==
            entry.path().lexically_normal()) {
            errors << entry.path().string()
                   << ": output path would overwrite the input\n";
            ++summary.failed;
            continue;
        }

        try {
            const std::string encoded = read_file(entry.path());
            const auto decoded =
                decode_base64(encoded, options.decode);
            const std::string rendered =
                render_output(decoded, options.format);

            std::filesystem::create_directories(
                output_path.parent_path(),
                error);
            if (error) {
                throw std::runtime_error(
                    "cannot create output directory '" +
                    output_path.parent_path().string() + "': " +
                    error.message());
            }

            write_file_atomic(
                output_path,
                rendered,
                options.force);
            ++summary.succeeded;
        } catch (const std::exception& exception) {
            errors << entry.path().string() << ": "
                   << exception.what() << '\n';
            ++summary.failed;
        }
    }

    return summary;
}

}  // namespace base64_tools
