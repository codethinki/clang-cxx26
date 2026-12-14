# CMake cache file for this fork's Linux CI (cmake -C .ci/fork/linux.cmake -S llvm).
# One fixed configuration for every run, so the compiler cache stays valid.
# Which tests run is decided separately by .ci/fork/select_tests.py.

set(CMAKE_BUILD_TYPE Release CACHE STRING "")
set(LLVM_ENABLE_PROJECTS "clang;clang-tools-extra;lld" CACHE STRING "")
set(LLVM_ENABLE_RUNTIMES "libcxx;libcxxabi;libunwind" CACHE STRING "")
set(LLVM_TARGETS_TO_BUILD "X86" CACHE STRING "")
set(LLVM_ENABLE_ASSERTIONS ON CACHE BOOL "")

# Linking clang needs a lot of memory; hosted runners have 16 GB.
set(LLVM_ENABLE_LLD ON CACHE BOOL "")
set(LLVM_PARALLEL_LINK_JOBS 2 CACHE STRING "")

# Tests on (CLANG_INCLUDE_TESTS only defaults from LLVM_INCLUDE_TESTS on a fresh configure).
set(LLVM_INCLUDE_TESTS ON CACHE BOOL "")
set(CLANG_INCLUDE_TESTS ON CACHE BOOL "")
set(LLVM_LIT_ARGS "-sv --timeout=1200 --time-tests" CACHE STRING "")

# Not needed for this fork's tests; keeps the build inside the runner limits.
set(LLVM_INCLUDE_BENCHMARKS OFF CACHE BOOL "")
set(LLVM_INCLUDE_EXAMPLES OFF CACHE BOOL "")
set(LLVM_INCLUDE_DOCS OFF CACHE BOOL "")
set(LLVM_ENABLE_BINDINGS OFF CACHE BOOL "")
set(CLANG_ENABLE_ARCMT OFF CACHE BOOL "")
set(LIBCXX_INCLUDE_BENCHMARKS OFF CACHE BOOL "")
set(LIBCXXABI_USE_LLVM_UNWINDER ON CACHE BOOL "")
