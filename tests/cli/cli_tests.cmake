if(NOT DEFINED CLI_BIN)
    message(FATAL_ERROR "CLI_BIN is not set")
endif()
if(NOT DEFINED WORK)
    message(FATAL_ERROR "WORK is not set")
endif()
if(NOT EXISTS "${CLI_BIN}")
    message(FATAL_ERROR "CLI binary not found: ${CLI_BIN}")
endif()

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

function(run_cli out_rc out_stdout out_stderr)
    execute_process(
        COMMAND "${CLI_BIN}" ${ARGN}
        RESULT_VARIABLE rc
        OUTPUT_VARIABLE stdout
        ERROR_VARIABLE stderr
    )
    set(${out_rc} "${rc}" PARENT_SCOPE)
    set(${out_stdout} "${stdout}" PARENT_SCOPE)
    set(${out_stderr} "${stderr}" PARENT_SCOPE)
endfunction()

function(assert_equal actual expected label)
    if(NOT "${actual}" STREQUAL "${expected}")
        message(FATAL_ERROR
            "${label}\n  expected: [${expected}]\n  actual:   [${actual}]")
    endif()
endfunction()

function(assert_contains haystack needle label)
    string(FIND "${haystack}" "${needle}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR
            "${label}\n  '${needle}' not found in [${haystack}]")
    endif()
endfunction()

set(expected_dump
    "00000000  48 65 6c 6c 6f                                    |Hello|\n")

# stdout defaults: readable dump.
run_cli(rc out err --string SGVsbG8=)
assert_equal("${rc}" "0" "string dump exit code")
assert_equal("${out}" "${expected_dump}" "string dump output")

# Explicit hex format on stdout.
run_cli(rc out err --string SGVsbG8= --format hex)
assert_equal("${rc}" "0" "string hex exit code")
assert_equal("${out}" "48656c6c6f\n" "string hex output")

# URL-safe input and the --string=<value> form for values starting with '-'.
run_cli(rc out err --string=-_8= --url-safe --format hex)
assert_equal("${rc}" "0" "url-safe exit code")
assert_equal("${out}" "fbff\n" "url-safe output")

# File output defaults to a hex string without a trailing newline.
set(hex_file "${WORK}/hello.hex")
run_cli(rc out err --string SGVsbG8= --output "${hex_file}")
assert_equal("${rc}" "0" "file output exit code")
file(READ "${hex_file}" hex_content)
assert_equal("${hex_content}" "48656c6c6f" "file hex content")

# Explicit dump output to a file.
set(dump_file "${WORK}/hello.dump.txt")
run_cli(rc out err --string SGVsbG8= --format dump --output "${dump_file}")
assert_equal("${rc}" "0" "dump file exit code")
file(READ "${dump_file}" dump_content)
assert_equal("${dump_content}" "${expected_dump}" "dump file content")

# Directory input writes next to each source and skips generated files.
set(input "${WORK}/input")
file(MAKE_DIRECTORY "${input}")
file(WRITE "${input}/a.b64" "SGVsbG8=")
file(WRITE "${input}/b.b64" "V29ybGQ=")

run_cli(rc out err --input "${input}")
assert_equal("${rc}" "0" "directory exit code")
assert_contains("${err}" "processed 2 file(s)" "directory summary")
file(READ "${input}/a.hex" a_hex)
file(READ "${input}/b.hex" b_hex)
assert_equal("${a_hex}" "48656c6c6f" "directory a.hex")
assert_equal("${b_hex}" "576f726c64" "directory b.hex")

run_cli(rc out err --input "${input}" --force)
assert_equal("${rc}" "0" "directory rerun with force exit code")
assert_contains("${err}" "processed 2 file(s)" "directory rerun summary")

# Binary output into a separate directory.
set(bin_out "${WORK}/bin-out")
run_cli(rc out err --input "${input}" --output "${bin_out}" --format bin)
assert_equal("${rc}" "0" "binary directory exit code")
file(READ "${bin_out}/a.bin" a_bin HEX)
assert_equal("${a_bin}" "48656c6c6f" "binary directory a.bin")

# Recursive directory processing preserves relative paths.
file(MAKE_DIRECTORY "${input}/sub")
file(WRITE "${input}/sub/c.b64" "Zm9v")
set(recursive_out "${WORK}/recursive-out")
run_cli(rc out err --input "${input}" --output "${recursive_out}" --recursive)
assert_equal("${rc}" "0" "recursive exit code")
file(READ "${recursive_out}/sub/c.hex" c_hex)
assert_equal("${c_hex}" "666f6f" "recursive c.hex")

# Extension filtering.
set(ext_dir "${WORK}/ext")
file(MAKE_DIRECTORY "${ext_dir}")
file(WRITE "${ext_dir}/data.b64" "SGVsbG8=")
file(WRITE "${ext_dir}/data.txt" "V29ybGQ=")
run_cli(rc out err --input "${ext_dir}" --ext .txt)
assert_equal("${rc}" "0" "extension filter exit code")
file(READ "${ext_dir}/data.hex" ext_hex)
assert_equal("${ext_hex}" "576f726c64" "extension filter output")

# Existing files require --force.
set(collision "${WORK}/collision")
file(MAKE_DIRECTORY "${collision}")
file(WRITE "${collision}/x.b64" "SGVsbG8=")
file(WRITE "${collision}/x.hex" "keep")
run_cli(rc out err --input "${collision}")
assert_equal("${rc}" "1" "collision exit code")
file(READ "${collision}/x.hex" collision_content)
assert_equal("${collision_content}" "keep" "collision preserves file")

run_cli(rc out err --input "${collision}" --force)
assert_equal("${rc}" "0" "collision force exit code")
file(READ "${collision}/x.hex" forced_content)
assert_equal("${forced_content}" "48656c6c6f" "collision force content")

# A bad file is reported but the batch continues.
set(bad_dir "${WORK}/bad")
file(MAKE_DIRECTORY "${bad_dir}")
file(WRITE "${bad_dir}/good.b64" "SGVsbG8=")
file(WRITE "${bad_dir}/bad.b64" "!!!")
run_cli(rc out err --input "${bad_dir}")
assert_equal("${rc}" "1" "bad file exit code")
assert_contains("${err}" "bad.b64" "bad file error")
assert_contains("${err}" "invalid base64" "bad file message")
file(READ "${bad_dir}/good.hex" good_content)
assert_equal("${good_content}" "48656c6c6f" "good file still decoded")

# stdin input.
file(WRITE "${WORK}/stdin.b64" "SGVsbG8=")
execute_process(
    COMMAND "${CLI_BIN}" --input - --format hex
    INPUT_FILE "${WORK}/stdin.b64"
    RESULT_VARIABLE stdin_rc
    OUTPUT_VARIABLE stdin_out
    ERROR_VARIABLE stdin_err
)
assert_equal("${stdin_rc}" "0" "stdin exit code")
assert_equal("${stdin_out}" "48656c6c6f\n" "stdin output")

# Usage errors exit with status 2.
run_cli(rc out err)
assert_equal("${rc}" "2" "missing source exit code")
assert_contains("${err}" "--string or --input" "missing source message")

run_cli(rc out err --string SGVsbG8= --input foo)
assert_equal("${rc}" "2" "duplicate source exit code")

run_cli(rc out err --string SGVsbG8= --format nope)
assert_equal("${rc}" "2" "invalid format exit code")

run_cli(rc out err --string SGVsbG8= --ext .b64)
assert_equal("${rc}" "2" "ext with string exit code")

set(existing_file "${WORK}/existing-file")
file(WRITE "${existing_file}" "keep")
run_cli(rc out err --input "${input}" --output "${existing_file}")
assert_equal("${rc}" "2" "directory output file exit code")

run_cli(rc out err --input "${input}/a.b64" --output "${bin_out}")
assert_equal("${rc}" "2" "file output directory exit code")

# Help and version.
run_cli(rc out err --help)
assert_equal("${rc}" "0" "help exit code")
assert_contains("${out}" "Usage: base64ToBin" "help output")

run_cli(rc out err --version)
assert_equal("${rc}" "0" "version exit code")
assert_contains("${out}" "base64ToBin 0.1.0" "version output")

message(STATUS "base64ToBin CLI tests passed")
