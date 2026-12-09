# AGENTS.md

## Project

- `base64-Tools` is a C++20 collection of small CLI tools. The current binary is `base64ToBin`; put shared logic in `src/core/` and future tools in `src/tools/<name>/`.
- Hard dependency rule: use only the C++20 standard library and Boost. Do not add other third-party libraries (e.g. CLI11, fmt, spdlog, nlohmann/json, GoogleTest) and do not use FetchContent/CPM/vcpkg to pull them in. Implement missing helpers with `<boost/...>` or the standard library.
- Target Linux. Dev toolchain: GCC 16, CMake 4.3, Boost 1.90 (headers and `program_options`) at `/usr/include/boost` and `/usr/lib64`.

## Build and test

- Use CMake >= 3.20 with C++20 and `CMAKE_CXX_EXTENSIONS OFF`.
- Configure (static by default; needs static Boost, libc, libstdc++): `cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug`
- Dynamic configure (when static libraries are unavailable): `cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DBASE64_TOOLS_STATIC=OFF`
- Static runtime only: `-DBASE64_TOOLS_STATIC_RUNTIME=ON`; mutually exclusive with `BASE64_TOOLS_STATIC`. Apply linkage to tool targets with `base64_tools_apply_linkage(<target>)`; do not add these options to test executables.
- Build: `cmake --build build -j`
- Run all tests: `ctest --test-dir build --output-on-failure`
- Run one test: `ctest --test-dir build -R <test-name-regex> --output-on-failure`, or run the binary directly: `./build/<test-binary> --run_test=<suite/case>`
- Use `find_package(Boost CONFIG REQUIRED COMPONENTS program_options)`, not the legacy `FindBoost` module (removed in CMake 4.x). `base64_tools_core` links `Boost::headers`; the CLI additionally links `Boost::program_options`.
- Boost.Test is the only allowed test framework. Use the header-only form (`<boost/test/included/unit_test.hpp>`) so tests need no extra link library, and `#define BOOST_TEST_MODULE <name>` before that include in exactly one test source file (see `tests/unit/test_main.cpp`). Register tests with `enable_testing()` / `add_test`.
- Unit tests: `./build/base64_tools_tests --run_test=<suite>` (suites: `base64`, `hexdump`, `output`, `file_io`, `batch`). CLI integration checks live in `tests/cli/cli_tests.cmake` and run as the `base64ToBin_cli` CTest.
- Compile with `-Wall -Wextra -Wpedantic` (GCC/Clang).

## Layout and behavior

- `base64ToBin` entrypoint: `src/tools/base64ToBin/main.cpp`; shared code in `src/core/`; tests in `tests/`.
- `base64ToBin` defaults: stdout uses `dump` (readable hexdump), file/directory output uses `hex` (continuous lowercase). Directory mode writes `<stem>.hex`, `.dump.txt`, or `.bin` next to each source, skips hidden files and its own generated extensions, and requires `--force` to overwrite.
- Keep data on stdout and status/errors on stderr. Exit codes: 0 success, 1 I/O or decode failure, 2 usage error.
- Keep build output in `build/` (gitignored). When adding CLI behavior, extend both the Boost.Test suite and `tests/cli/cli_tests.cmake`.
