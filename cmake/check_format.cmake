# Fail if git-clang-format would modify any changed C++ lines.
# Variables provided by the format-check custom target:
#   GIT_CLANG_FORMAT - path to git-clang-format
#   SOURCE_DIR       - repository root
#   FORMAT_BASE      - git revision to diff against (default HEAD)

execute_process(
    COMMAND "${GIT_CLANG_FORMAT}" --diff -f "${FORMAT_BASE}"
    WORKING_DIRECTORY "${SOURCE_DIR}"
    OUTPUT_VARIABLE format_diff
    ERROR_VARIABLE format_error
    RESULT_VARIABLE result)

# --diff exits 1 when it finds changes; that is the condition we report below.
if(NOT result EQUAL 0 AND NOT result EQUAL 1)
    message(FATAL_ERROR "git-clang-format failed (${result}): ${format_error}")
endif()

# git-clang-format prints informational messages even when there is nothing
# to do; treat those as success.
foreach(noop_message
        "no modified files to format"
        "clang-format did not modify any files")
    string(REPLACE "${noop_message}" "" format_diff "${format_diff}")
endforeach()
string(STRIP "${format_diff}" format_diff)

if(NOT format_diff STREQUAL "")
    message(FATAL_ERROR
        "Formatting issues in changed lines.\n"
        "Run: cmake --build build --target format\n\n${format_diff}")
endif()

message(STATUS "Formatting check passed for changes since ${FORMAT_BASE}")
