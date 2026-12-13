# Run git-clang-format on changed lines. It exits 1 after applying changes,
# which is success for this target; only other exit codes are errors.

execute_process(
    COMMAND "${GIT_CLANG_FORMAT}"
            --binary "${CLANG_FORMAT}"
            -f "${FORMAT_BASE}"
    WORKING_DIRECTORY "${SOURCE_DIR}"
    RESULT_VARIABLE result)

if(NOT result EQUAL 0 AND NOT result EQUAL 1)
    message(FATAL_ERROR "git-clang-format failed (${result})")
endif()
