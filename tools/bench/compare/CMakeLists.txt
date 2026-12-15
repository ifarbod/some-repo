# SPDX-FileCopyrightText: 2026 iFarbod
#
# SPDX-License-Identifier: LicenseRef-Proprietary

# Builds `ib-bench-upstream`: the benchmark suites of ib (src/ib/**/*_bench.cpp), measured by upstream Google
# Benchmark instead of ib::bench. tools/bench/compare.py holds its results against the ones of `ib-bench`.
#
# This is a development tool. It is the only build in the repository that uses the C++ standard library, it
# is not part of the xmake build, and nothing of it is linked into ib. See README.md for how to run it.

cmake_minimum_required(VERSION 3.24)

project(ib_bench_compare LANGUAGES CXX)

# Google Benchmark v1.10.0, the commit that docs/THIRD_PARTY.md pins and that ib::bench was ported from
set(IB_BENCH_UPSTREAM_COMMIT "a6b4a9f00b36c19af9997d68a1cf6e0b5b3d032c")

set(IB_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.." CACHE PATH "The root of the ib repository")
set(IB_LIBRARY "" CACHE FILEPATH "The static library of ib that xmake built: release mode, --lto=n, the same compiler")
set(IB_BENCH_UPSTREAM_DIR "" CACHE PATH
    "A checkout of Google Benchmark at the pinned commit. When empty, the commit is fetched from GitHub")

get_filename_component(IB_ROOT "${IB_ROOT}" ABSOLUTE)

if(NOT IB_LIBRARY)
    message(FATAL_ERROR
        "IB_LIBRARY is not set. Build ib first (xmake f -m release --lto=n && xmake build ib ib-bench) and pass "
        "the library, for example -DIB_LIBRARY=${IB_ROOT}/build/linux/x86_64/release/libib.a")
endif()
if(NOT EXISTS "${IB_LIBRARY}")
    message(FATAL_ERROR "IB_LIBRARY does not exist: ${IB_LIBRARY}")
endif()

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

# MARK: upstream

# the library and nothing else of it, and no link time optimization: neither side of the comparison has any
set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
set(BENCHMARK_ENABLE_GTEST_TESTS OFF CACHE BOOL "" FORCE)
set(BENCHMARK_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
set(BENCHMARK_INSTALL_DOCS OFF CACHE BOOL "" FORCE)
set(BENCHMARK_ENABLE_WERROR OFF CACHE BOOL "" FORCE)
set(BENCHMARK_ENABLE_LTO OFF CACHE BOOL "" FORCE)
set(BENCHMARK_ENABLE_LIBPFM OFF CACHE BOOL "" FORCE)

if(IB_BENCH_UPSTREAM_DIR)
    # a checkout that is given is taken as it is, but not without a word when it is another commit
    find_package(Git QUIET)
    if(Git_FOUND)
        execute_process(
            COMMAND "${GIT_EXECUTABLE}" -C "${IB_BENCH_UPSTREAM_DIR}" rev-parse HEAD
            OUTPUT_VARIABLE IB_BENCH_UPSTREAM_HEAD
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET)
        if(NOT IB_BENCH_UPSTREAM_HEAD STREQUAL IB_BENCH_UPSTREAM_COMMIT)
            message(WARNING
                "${IB_BENCH_UPSTREAM_DIR} is at '${IB_BENCH_UPSTREAM_HEAD}', the pinned commit is "
                "${IB_BENCH_UPSTREAM_COMMIT}. The comparison is against whatever is checked out there.")
        endif()
    endif()
    add_subdirectory("${IB_BENCH_UPSTREAM_DIR}" upstream EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(
        googlebenchmark
        GIT_REPOSITORY https://github.com/google/benchmark.git
        GIT_TAG "${IB_BENCH_UPSTREAM_COMMIT}")
    FetchContent_MakeAvailable(googlebenchmark)
endif()

# MARK: the suites

file(GLOB_RECURSE IB_BENCH_SUITES CONFIGURE_DEPENDS "${IB_ROOT}/src/ib/*_bench.cpp")
list(LENGTH IB_BENCH_SUITES IB_BENCH_SUITE_COUNT)
message(STATUS "ib-bench-upstream: ${IB_BENCH_SUITE_COUNT} suite files from ${IB_ROOT}/src/ib")

add_executable(ib-bench-upstream upstream_main.cpp ${IB_BENCH_SUITES})

# The flags that decide what code comes out are the ones xmake gives `ib-bench` in release mode: C++26, -O3,
# NDEBUG, hidden visibility, exceptions as the compiler has them by default.
set_target_properties(ib-bench-upstream PROPERTIES
    CXX_STANDARD 26
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON)

# the stand-in for ib/bench.hpp has to be found before the real one
target_include_directories(ib-bench-upstream BEFORE PRIVATE "${CMAKE_CURRENT_LIST_DIR}/shim")
target_include_directories(ib-bench-upstream PRIVATE "${IB_ROOT}/src")

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    # A value that cannot be written to goes to an overload of DoNotOptimize that upstream has deprecated. It
    # is the barrier ib::bench puts around such a value, so the warning is noise here.
    target_compile_options(ib-bench-upstream PRIVATE -Wall -Wextra -Wno-deprecated-declarations)
endif()

target_link_libraries(ib-bench-upstream PRIVATE benchmark::benchmark "${IB_LIBRARY}")

# what ib needs from the system, as xmake.lua has it
if(WIN32)
    target_compile_definitions(ib-bench-upstream PRIVATE NOMINMAX)
    target_link_libraries(ib-bench-upstream PRIVATE dbghelp advapi32)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_link_libraries(ib-bench-upstream PRIVATE dl pthread m rt)
elseif(CMAKE_SYSTEM_NAME MATCHES "BSD")
    target_link_libraries(ib-bench-upstream PRIVATE pthread m)
endif()
