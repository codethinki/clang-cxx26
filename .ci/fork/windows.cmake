# CMake cache file for this fork's Windows CI (cmake -C .ci/fork/windows.cmake -S llvm).
# One fixed configuration for every run, so the compiler cache stays valid.
# Which tests run is decided separately by .ci/fork/select_tests.py.

set(CMAKE_BUILD_TYPE Release CACHE STRING "")
set(LLVM_ENABLE_PROJECTS "clang;clang-tools-extra;lld" CACHE STRING "")
set(LLVM_ENABLE_RUNTIMES "libcxx;compiler-rt" CACHE STRING "")
set(LLVM_TARGETS_TO_BUILD "X86" CACHE STRING "")
set(LLVM_ENABLE_ASSERTIONS ON CACHE BOOL "")

# clang-cl with lld-link. ccache supports neither precompiled headers here nor
# the way CMake asks clang-cl for header dependencies.
set(CMAKE_USER_MAKE_RULES_OVERRIDE "${CMAKE_CURRENT_LIST_DIR}/windows-rules.cmake" CACHE FILEPATH "")
set(LLVM_ENABLE_LLD ON CACHE BOOL "")
set(LLVM_PARALLEL_LINK_JOBS 2 CACHE STRING "")
set(CMAKE_DISABLE_PRECOMPILE_HEADERS ON CACHE BOOL "")

# Do not pick up libraries that happen to be installed on the runner.
set(LLVM_ENABLE_ZLIB OFF CACHE STRING "")
set(LLVM_ENABLE_ZSTD OFF CACHE STRING "")
set(LLVM_ENABLE_LIBXML2 OFF CACHE STRING "")
set(LLVM_ENABLE_DIA_SDK OFF CACHE BOOL "")

# Tests on (CLANG_INCLUDE_TESTS only defaults from LLVM_INCLUDE_TESTS on a fresh configure).
set(LLVM_INCLUDE_TESTS ON CACHE BOOL "")
set(CLANG_INCLUDE_TESTS ON CACHE BOOL "")
set(LLVM_LIT_ARGS "-sv --timeout=1200 --time-tests" CACHE STRING "")

# libc++ needs only the builtins of compiler-rt (128-bit division).
set(LIBCXX_USE_COMPILER_RT ON CACHE BOOL "")
set(COMPILER_RT_INCLUDE_TESTS OFF CACHE BOOL "")
set(COMPILER_RT_BUILD_SANITIZERS OFF CACHE BOOL "")
set(COMPILER_RT_BUILD_XRAY OFF CACHE BOOL "")
set(COMPILER_RT_BUILD_LIBFUZZER OFF CACHE BOOL "")
set(COMPILER_RT_BUILD_PROFILE OFF CACHE BOOL "")
set(COMPILER_RT_BUILD_CTX_PROFILE OFF CACHE BOOL "")
set(COMPILER_RT_BUILD_MEMPROF OFF CACHE BOOL "")
set(COMPILER_RT_BUILD_ORC OFF CACHE BOOL "")

# Not needed for this fork's tests; keeps the build inside the runner limits.
set(LLVM_INCLUDE_BENCHMARKS OFF CACHE BOOL "")
set(LLVM_INCLUDE_EXAMPLES OFF CACHE BOOL "")
set(LLVM_INCLUDE_DOCS OFF CACHE BOOL "")
set(LLVM_ENABLE_BINDINGS OFF CACHE BOOL "")
set(LIBCXX_INCLUDE_BENCHMARKS OFF CACHE BOOL "")
