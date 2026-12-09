# base64-Tools

A small collection of command-line tools for working with base64-encoded data.
The first tool is `base64ToBin`, which decodes base64 and emits the bytes as a
hexdump, a continuous hex string, or raw binary data.

Dependencies are limited to C++20, CMake, and Boost.

## Build

The CLI tools are linked statically by default, so the resulting binaries do
not depend on shared Boost, libstdc++, libgcc, or libc libraries. Static
libraries for Boost, the C++ runtime, and the C runtime must be installed.

On Fedora:

```sh
sudo dnf install boost-static glibc-static libstdc++-static
```

Then configure and build:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

If static libraries are not available, build dynamically instead:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBASE64_TOOLS_STATIC=OFF
cmake --build build -j
```

`-DBASE64_TOOLS_STATIC_RUNTIME=ON` is an alternative that links only libgcc
and libstdc++ statically while using shared Boost libraries. It is mutually
exclusive with `BASE64_TOOLS_STATIC`. The static link options are applied to
the tool executables only; the test executables stay dynamic.

Run the tests:

```sh
ctest --test-dir build --output-on-failure
```

## base64ToBin

```text
Usage: base64ToBin [options]

  -s, --string <arg>   Base64 string to decode
  -i, --input <arg>    Input file or directory ('-' reads stdin)
  -o, --output <arg>   Output file or directory
  -F, --format <arg>   Output format: hex, dump, or bin
      --ext <arg>      Comma-separated extensions for directory input
      --force          Overwrite existing output files
  -r, --recursive      Process directories recursively
      --url-safe       Accept the URL-safe base64 alphabet
      --strict         Require canonical padding and trailing bits
  -q, --quiet          Suppress status messages
  -h, --help           Show this help
      --version        Show version
```

Exactly one of `--string` and `--input` must be supplied. Because URL-safe
base64 can start with `-`, pass such values as `--string=<value>` rather than
`--string <value>` so they are not parsed as options.

### Examples

```sh
# Readable hexdump on stdout
base64ToBin --string SGVsbG8=

# Continuous hex string on stdout
base64ToBin --string SGVsbG8= --format hex

# Decode a file to raw bytes
base64ToBin --input data.b64 --format bin --output data.bin

# Decode every file in a directory; write <name>.hex next to each source
base64ToBin --input ./encoded

# Decode recursively into a separate output tree
base64ToBin --input ./encoded --output ./decoded --recursive
```

### Output formats

| Format | stdout default | File default | Extension |
| --- | --- | --- | --- |
| `dump` | yes | | `.dump.txt` |
| `hex` | | yes | `.hex` |
| `bin` | | | `.bin` |

- `hex` is a continuous lowercase hex string such as `48656c6c6f`.
- `dump` is an xxd-like listing with offset, hex bytes, and an ASCII column.
- `bin` writes the decoded bytes unchanged. Binary output to a terminal is
  refused; redirect stdout or use `--output`.

### Directory input

- Directories are processed non-recursively unless `--recursive` is given.
- All regular, non-hidden files are considered.
- Generated files (`.hex`, `.bin`, `.dump.txt`) are skipped so that a repeated
  run does not try to decode its own output.
- Use `--ext .b64,.txt` to restrict which files are processed.
- Without `--output`, each result is written next to its source. With
  `--output`, the directory (and, when recursive, the relative subdirectory
  structure) is created under the output directory.
- Existing outputs are not overwritten unless `--force` is given.
- One bad input file does not stop the batch; the tool reports the error,
  continues, and exits with status 1 if any file failed.

### Base64 handling

- ASCII whitespace inside input is ignored.
- Standard base64 is used by default. `--url-safe` additionally accepts `-`
  and `_`.
- Missing padding is accepted by default. `--strict` requires canonical
  padding and zero trailing bits.
- A file is treated as one base64 document, not as multiple records.

### Exit codes

- `0`: success
- `1`: read, decode, or write failure
- `2`: invalid command line

## Project layout

```text
src/core/               shared decoding, formatting, file and batch logic
src/tools/base64ToBin/  CLI entrypoint
tests/unit/             Boost.Test unit tests
tests/cli/              CTest integration checks
```
