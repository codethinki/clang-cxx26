# Self-hosted Clang libraries

Goal: the Clang libraries (`clang-libraries`, `LLVM_ENABLE_PROJECTS=clang`,
X86 only) build with this fork's own compiler and libc++, so tools built with
the same toolchain (c+2's `cp2` and its checker `cp2check`) can link them.
Libraries built with clang-cl and the MSVC STL are ABI-incompatible with
libc++ (`std::string` and friends differ).

Build: `.ci/fork/build-selfhost-libs.ps1 -Install <fork install> -Toolchain <c+2's cmake/toolchains/clang-cxx26.cmake>`.
LLVM itself builds as C++17.

With `-Train` it also trains a profile (PGO): the libraries then need 26-31%
less CPU time. For that it builds Clang twice.

## Fixes

| # | Category | Where | Fix |
|---|---|---|---|
| 1 | LLVM source: language linkage | `llvm/include/llvm/ADT/StringExtras.h` (`to_float`) | Take `strtof`/`strtod`/`strtold` as a generic callable: their language linkage is implementation-defined, and C and C++ function types are distinct ([dcl.link]p1). |
| 2 | LLVM source: language linkage | `llvm/lib/Support/Windows/Signals.inc` | dbghelp typedefs and the Win32 callbacks (`LLVMUnhandledExceptionFilter`, `LLVMConsoleCtrlHandler`, `findModuleCallback`) declared `extern "C"`. |
| 3 | LLVM source: language linkage | `llvm/lib/Support/Windows/Threading.inc` | Explicit cast of the thread proxy (a member function template, cannot be `extern "C"`) for `_beginthreadex`. |
| 4 | Fork bug: compiler | `clang/lib/Sema/SemaDeclCXX.cpp` (`MarkClassAllocationFunctionsReferenced`) | A deleted class `operator delete(void *)` was diagnosed at every constructor/destructor definition (hit `llvm/Support/YAMLParser.h`). Skip deleted functions. Test: `clang/test/SemaCXX/deleted-class-operator-delete.cpp`. |
| 5 | Fork bug: libc++ | `libcxx/include/tuple` (`__apply_result_t`) | In C++17, `std::apply` found by ADL hard-errored on a non-tuple-like argument (`tuple_size_v` instantiation; hit `llvm/Support/CommandLine.h`). Use `tuple_size<T>::value`. Test: `libcxx/test/std/utilities/tuple/tuple.tuple/tuple.apply/apply_adl.compile.pass.cpp`. |
| 6 | Fork bug: compiler | `clang/lib/Sema/SemaOverload.cpp` (`TryReferenceInit`) | CWG2801 was applied to a conversion function's result in initialization but not in overload resolution, so a `T &&` candidate that initialization rejects won over the viable `const T &` one (hit `DenseMap::operator[]` with `TrackingVH`, `DebugLoc`, `CFGBlock::AdjacentBlock` keys). Test: `clang/test/SemaCXX/cwg2801-reference-related-no-temporary.cpp`. |
| 7 | LLVM source: language linkage | `clang/tools/libclang/CIndex.cpp`, `CIndexHigh.cpp` | Visitors passed as `CXCursorVisitor` declared `extern "C"`; a static member trampoline replaced by a free function. |
| 8 | Toolchain (link) | consumer's toolchain / build script | libc++ for the vcruntime ABI leaves `std::set_new_handler` to `msvcprt` (upstream's clang-cl test configs link it too): link `-lmsvcprt`. CMake's platform defaults replace a toolchain's `CMAKE_CXX_STANDARD_LIBRARIES_INIT`, so the script sets the full list. |

Fork bugs 4, 5 and 6 belong upstream (`spwn02/clang-cxx26`) and are to be
filed there with a repro.

## Result

- Libraries: `<build dir>/lib/*.lib` (static, release, `/MD`), headers in
  `llvm/include`, `clang/include` and `<build dir>/include`,
  `<build dir>/tools/clang/include`.
- CMake package: `find_package(Clang CONFIG)` with
  `Clang_DIR=<build dir>/lib/cmake/clang` (it finds LLVM next to it). A
  consumer needs the same toolchain and `-lmsvcprt` (fix 8).
- Checked: a C++26 program built with the fork toolchain links
  `clangTooling`, parses a translation unit and walks its AST.

## Not covered

- Linux: `llvm/lib/Support/Unix/Threading.inc` passes the C++ thread proxy to
  `pthread_create` (takes an `extern "C"` function pointer), the same pattern
  as fix 3. Untested here.
