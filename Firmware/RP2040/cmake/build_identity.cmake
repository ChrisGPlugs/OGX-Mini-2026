# Invoked by the firmware target immediately before compilation.
execute_process(COMMAND git rev-parse --verify HEAD
    WORKING_DIRECTORY "${SOURCE_DIR}"
    OUTPUT_VARIABLE COMMIT OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET RESULT_VARIABLE GIT_RESULT)
string(LENGTH "${COMMIT}" COMMIT_LEN)
set(TREE_STATE "unknown")
if(GIT_RESULT EQUAL 0 AND COMMIT_LEN EQUAL 40 AND COMMIT MATCHES "^[0-9a-f]+$")
    execute_process(COMMAND git diff --quiet HEAD --ignore-submodules=all
        WORKING_DIRECTORY "${SOURCE_DIR}"
        ERROR_QUIET RESULT_VARIABLE DIFF_RESULT)
    if(DIFF_RESULT STREQUAL "0")
        set(TREE_STATE "clean")
    elseif(DIFF_RESULT STREQUAL "1")
        set(TREE_STATE "dirty")
    endif()
else()
    set(COMMIT "unknown")
endif()
# CMake honors SOURCE_DATE_EPOCH for reproducible builds.
string(TIMESTAMP BUILT_AT "%Y-%m-%dT%H:%M:%SZ" UTC)
file(MAKE_DIRECTORY "${OUTPUT_DIR}")
configure_file("${CMAKE_CURRENT_LIST_DIR}/build_identity.h.in"
    "${OUTPUT_DIR}/ogxm_build_identity.h" @ONLY)
