# Macro example suite, slice 0 - Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Fix the two compiler gaps the examples need (G4 range diagnostics, G1 macro/function lookup), then build all eleven example macros on today's fork API, with behaviour, diagnostics, completion and editor tests, and file every gap they hit.

**Architecture:** Each example is user code: one header in `cxx26/examples/macros/include/` defines a global expression macro plus a support namespace; a shared `macro_kit.h` holds the token helpers every example needs. Tests reach the one canonical copy by include path: libc++ run tests (values and produced types), clang lit tests (diagnostics, fix-its, roles, completion, large inputs), clangd replay scenarios (the owner's Neovim stack), and a separate CMake examples build that fetches Lyra for `args!`.

**Tech Stack:** C++29 fork (`-std=c++29`, P4380 expression macros, P2996 reflection, P2806 do expressions, P3394 annotations), `<__meta/token_locations.h>` (`std::meta::__x`), clang lit + FileCheck, libc++ lit, clangd replay harness (`cxx26/dev/clangd-replay`), CMake + Ninja, Lyra 1.8.0.

**Spec:** `cxx26/dev/macro-examples/macro-examples-design.md` (approved 2026-12-13). Slices 1-6 get their own plans after this slice's gap list exists.

**Issues:** epic #565; slice 0 #564 (this plan); slice 1 #558 (K1, K2, K11), slice 2 #559 (K3, K8, K9, K10), slice 3 #560 (K4), slice 4 #561 (K5, K6), slice 5 #562 (K7), slice 6 #563 (papers). In the steps, "the slice-0 issue" is #564 and a K item's slice issue is the one listed here.

## Global Constraints

- C++29 only. Every test is `-std=c++29`; libc++ tests live under `libcxx/test/std/experimental/token-injection/` whose `lit.local.cfg` already skips other modes.
- Examples are user code in the global namespace. Macros are global (`html`, `format`, `println`, `sql`, `regex`, `json`, `bitflags`, `grammar`, `qty`, `args`, `tr`, `tex`). Support namespaces: `html_lib`, `sql_lib`, `json_lib`, `regex_lib`, `units`, `i18n`, shared helpers `macro_kit`. Nothing in `std`; no reserved names in example code.
- The fork API is used only through `#include <__meta/token_locations.h>` and `namespace mx = std::meta::__x;`. No new `__x` names in this slice.
- Completion practice: when `macro_kit::completing(ts)` is true the macro reports no `mx::__error`, treats unfinished DSL constructs as closed, and injects the C++ piece that contains the completion token.
- An input with no token to point at (an empty invocation) is reported with `std::constexpr_error_str` at the invocation, unless the empty input has a valid result (stated per example).
- "Did you mean": `macro_kit::closest` with Levenshtein distance at most `max(1, name.size() / 3)`, computed only on the error path; the message is `<message>; did you mean '<name>'?` with a replace fix-it, or just `<message>` when nothing is close.
- No third-party code is committed. Lyra comes from `FetchContent` at tag `1.8.0`, commit `4186a07f52392aaac31726c64c574d3496cdc13a`, in the examples build only.
- Builds: `nice ninja -C build-llvm -j6 <targets>`; never rebuild the compiler while a lit run uses it; prune `Output/` dirs after the gate (`/home` had 24 GB free on 2026-12-13; check `df -h /home` before a full build).
- Commits: one per task, message style `[clang] ...` / `[examples] ...`, no `Co-Authored-By` or Claude trailers (owner rule). Do not push until Task 16's gate is green.
- GitHub: always `gh ... -R spwn02/clang-cxx26`; no private project names in issue text; never close an issue without advisor validation; gaps go to the slice-0 issue as comments when found.
- Commands used throughout:
  - clang lit: `build-llvm/bin/llvm-lit -sv <paths>`
  - libc++: `libcxx/utils/libcxx-lit build-libcxx -sv --param std=c++29 <paths>` (run `nice ninja -C build-libcxx -j6 cxx-test-depends` first only if `libcxx/include` changed)
  - replay: `cxx26/dev/clangd-replay/run-all.sh "$PWD/build-llvm/bin/clangd" 2>&1 | grep -E 'FAIL|PASS'` (absolute clangd path; its exit code is unreliable, grep `FAIL`)
  - examples build: `cmake -G Ninja -S cxx26/examples/macros -B build-examples -DCMAKE_CXX_COMPILER=$HOME/.local/opt/clang-cxx29-local/bin/clang++ && nice ninja -C build-examples -j6 && ctest --test-dir build-examples --output-on-failure`
- Role kind numbers in `-Rmacro-role` output (`remark: macro role kind=K modifiers=M expansion=E`): variable 0, parameter 2, field 6, class_ 8, enum_constant 11, type 13, namespace_ 14, macro 18, operator_ 20, bracket 21. Modifier bits: declaration 1, readonly 16. Completion kinds (`remark: macro completion kind=K label=L insert=I`): text 0, method 1, property 2, class_ 3, field 4, variable 5, keyword 6, value 7. Slice 0 uses only the kinds that exist; K1's new kinds (string, keyword, number, regexp, decorator, event) are slice 1.
- Expansion checks: `-Xclang -ast-print` prints an invocation unexpanded (`twice!(^^{ n + 1 })`, probe 2026-12-13); use `-Xclang -ast-dump -Xclang -ast-dump-filter=<function>`, where the expansion is the last child of `CXXMacroInvocationExpr`.
- Braces, brackets and parentheses must balance inside an invocation: the compiler rejects `tex!(\sqrt{2)` with "expected '}'" before the macro runs (probe 2026-12-13). No example reports unbalanced brackets itself.

## Deviations from the design

Probes and planning on 2026-12-13 changed these; an executor reading both documents follows the plan:

- Expansion checks use `-ast-dump` with a filter, not `-ast-print` (which prints the invocation unexpanded).
- `tex!`: unbalanced braces are the compiler's error before the macro runs, so the design's "note at the opening brace" is out of reach.
- `sql!`: no joins in the subset, so no "ambiguous column" error (plan call).
- `grammar!`: a sequence is a `std::tuple` inside the rule's struct, and a reference is `std::unique_ptr` exactly when it closes a cycle (plan call within the design's "indirection where a rule reaches itself").
- `args!`: `parse` throws `std::runtime_error` on a Lyra failure (the design shows only the success path).
- Evidence: per-example ClangdTests start in slice 1 (slice 0 changes no clangd code); the large-input replay stands in for the 2026-10 stress harness, which no longer exists.
- Issues carry labels `cxx29` (and `tracking` on the epic) but no milestone: milestone 13 (P4380) is closed, and epic #533 had none.

## Review Focus

1. An invocation inside a function template whose arguments are dependent (`format!("{v}")` in `template <class T> std::string show(T v)`): expected to expand at instantiation and give the same result as outside a template. Test in Task 8.
2. Empty input for every example (`html!()`, `json!({})`, `format!("")`, `bitflags!(e : std::uint8_t {})`, `grammar!(g {})`, ...): a valid empty result or one located/invocation error, never "did not produce a token sequence" or a crash. A test row in every example task.
3. Non-ASCII text in string literals (`html!(<p>"Größe ✓"</p>)`, `format!("Größe: {n} ✓")`, `json!({"name": "Zoë"})`): bytes preserved, escaping never splits a UTF-8 sequence. Tests in Tasks 6, 7, 8.
4. One example macro inside another's C++ hole (`html!(<p>{ format!("{n} items") }</p>)`): both expand. Test in Task 8.
5. An example macro defined in a header that is a PCH, or used inside a named module, then invoked or called from the main file: same result, diagnostics at the main file's tokens. Tests in Task 15.

---

## File structure

```
cxx26/examples/macros/
  README.md                  what each example shows and produces, how to build
  CMakeLists.txt             examples build (fork toolchain, Lyra FetchContent, CTest)
  include/macro_kit.h        shared token helpers (Task 3)
  include/<name>.h           one per example: macro + support namespace (Tasks 4-14)
  demo/<name>.cpp            runnable demo per example, built by CMakeLists.txt
  test/args_test.cpp         args! run test (needs Lyra, so not a libc++ test)
libcxx/test/std/experimental/token-injection/examples/
  macro-kit.pass.cpp, <name>.pass.cpp, println.sh.cpp
clang/test/Reflection/macro-examples/
  <name>.cpp                 diagnostics (-verify), fix-its, roles, completion, large input
  Inputs/gen_large.py        large-input generator, one subcommand per example
  Inputs/lyra-stub/lyra/lyra.hpp   declarations only, enough for -fsyntax-only of args!
  g4-range-diagnostics.cpp, g1-macro-function-lookup.cpp, json-pch.cpp, sql-module.cppm
cxx26/dev/clangd-replay/scenarios/example-<name>/   t.cpp, flags, steps.json, expect
cxx26/dev/macro-examples/measure-clangd.sh          rebuild-time measurement (Task 15)
```

Paths from `clang/test/Reflection/macro-examples/` use
`-I %S/../../../../cxx26/examples/macros/include` and the usual
`-nostdinc++ -isystem %S/../../../../libcxx/include -idirafter %S/../../../../build-libcxx/include/c++/v1`.
libc++ tests use `// ADDITIONAL_COMPILE_FLAGS: -I %{libcxx-dir}/../cxx26/examples/macros/include`.
Replay `flags` use `-I @REPO@/cxx26/examples/macros/include` after the usual `@REPO@` libc++ flags (copy them from `scenarios/macro-token-roles/flags`).

---

### Task 1: G4 - two-token diagnostics carry their range

**Files:**
- Modify: `clang/lib/AST/ExprConstantMeta.cpp` (`macro_located_diagnostic`, about line 2810)
- Test: `clang/test/Reflection/macro-examples/g4-range-diagnostics.cpp`

**Interfaces:**
- Produces: `mx::__error(first, last, msg)`, `__warning(first, last, msg)`, `__note(first, last, msg)` report at `first` with the source range `first` through the end of `last`. Later tasks rely on range notes (`qty!`, `tex!`, `html!`).

- [ ] **Step 1: Write the failing test.** A macro `span3` that calls `mx::__error(ts[0], ts[2], "three tokens")` and `mx::__note(ts[0], ts[1], "two tokens")` on `span3!(alpha + beta)`. RUN lines: `-verify` (the error and note at the line), and `-fdiagnostics-print-source-range-info` piped to FileCheck with `CHECK: {[[@LINE]]:{{[0-9]+}}-[[@LINE]]:{{[0-9]+}}}: error: three tokens` where the range ends after `beta` (pin the exact columns of the test line), and the note's range ends after `+`. Also check that the one-token form prints no range.
- [ ] **Step 2: Run it.** `build-llvm/bin/llvm-lit -sv clang/test/Reflection/macro-examples/g4-range-diagnostics.cpp` - FAIL: no `{l:c-l:c}` range is printed.
- [ ] **Step 3: Implement.** In `macro_located_diagnostic`, when `TokenLast` is set and both locations are valid and in the same file, stream `CharSourceRange::getTokenRange(TokenFirst->getLocation(), TokenLast->getLocation())` into the `PartialDiagnostic`. Check the two-token `__role` and the fix-it range constructors use `TokenLast` the same way; fix and test any that do not.
- [ ] **Step 4: Rebuild and run.** `nice ninja -C build-llvm -j6 clang && build-llvm/bin/llvm-lit -sv clang/test/Reflection/macro-examples/g4-range-diagnostics.cpp clang/test/Reflection` - all PASS.
- [ ] **Step 5: Commit** `[clang] Located macro diagnostics on a token range carry the range (G4)`.

### Task 2: G1 - `name!(...)` sees only macros, `name(...)` only functions

**Files:**
- Modify: `clang/lib/Sema/SemaExpr.cpp` (`Sema::GetMacroParameterShape` about line 7255; `Sema::BuildDeclarationNameExpr` about line 3360; the macro check in `BuildResolvedCallExpr` about line 8636)
- Modify: `clang/lib/Sema/SemaOverload.cpp` (`AddArgumentDependentLookupCandidates`: skip expression macros)
- Modify: `clang/docs/LanguageExtensions.rst` (Token Sequence Injection section: a deviation paragraph)
- Test: `clang/test/Reflection/macro-examples/g1-macro-function-lookup.cpp`

**Interfaces:**
- Produces: a lookup result that mixes macros and functions is filtered by use: the macro subset for `name!(...)`, the non-macro subset (plus ADL candidates, never macros) for `name(...)`. If the kept subset is empty the existing errors remain (`err_not_a_macro`, `err_macro_requires_invocation`), except that `name(...)` with only macros found and ADL candidates available uses the ADL candidates.

- [ ] **Step 1: Write the failing test**, `-fsyntax-only -Xclang -verify`, with a global macro `format` (returns `^^{ std::format(\(ts)) }`). Each valid case is a function whose body must compile (`std::string r = ...;`); the file has no other diagnostics than the `expected-error` lines:
  - using-directive: in `namespace with_using { using namespace std; std::string a(int n) { return format!("{}", n); } std::string b(int n) { return format("{}", n); } }`.
  - ADL, no using-directive: `std::string c(std::string s) { return format("{}", s); }` (finds `std::format`).
  - `std::string d(std::string s) { return format!("{}", s); }`.
  - An ADL-found macro is not a candidate: `namespace adl { struct T {}; __macro pick(std::meta::token_sequence ts); int pick(T, int); }` then `int e() { return pick(adl::T{}, 1); }`.
  - Still errors: `nomacro!()` where `nomacro` is only a function (`expected-error {{'nomacro' is not an expression macro}}`); `onlymacro(1)` where `onlymacro` is only a macro and no ADL applies (`expected-error {{must be invoked as onlymacro!(...)}}`). Copy the exact message text from `DiagnosticSemaKinds.td`.
- [ ] **Step 2: Run it** - FAIL on `a`, `b` and `c` ("'format' is not an expression macro", "must be invoked as format!(...)").
- [ ] **Step 3: Implement** the filtering in the three Sema sites and the ADL candidate skip. Keep `CXXOperatorName` handling as it is.
- [ ] **Step 4: Rebuild and run** `nice ninja -C build-llvm -j6 clang`, then `build-llvm/bin/llvm-lit -sv clang/test/Reflection clang/test/SemaCXX clang/test/Parser` and `libcxx/utils/libcxx-lit build-libcxx -sv --param std=c++29 libcxx/test/std/experimental/token-injection`. All PASS.
- [ ] **Step 5: Fresh-process loop.** `for i in $(seq 25); do build-llvm/bin/llvm-lit -q clang/test/Reflection/macro-examples/g1-macro-function-lookup.cpp || echo FAIL $i; done` - no FAIL.
- [ ] **Step 6: Document** in `LanguageExtensions.rst`: a lookup that finds both kinds is filtered by the form of use; this is a fork deviation (P4380R1 gives no rule; the ported prototype refused mixed sets).
- [ ] **Step 7: Commit** `[clang] Expression macros and functions of one name coexist in a lookup (G1)`.

### Task 3: Examples scaffolding and `macro_kit`

**Files:**
- Create: `cxx26/examples/macros/README.md`, `CMakeLists.txt`, `include/macro_kit.h`, `demo/hello_kit.cpp`
- Create: `libcxx/test/std/experimental/token-injection/examples/macro-kit.pass.cpp`
- Create: `clang/test/Reflection/macro-examples/Inputs/gen_large.py`
- Modify: `.gitignore` (add `/build-examples/` if `git status` shows it)

**Interfaces:**
- Produces (`namespace macro_kit`, all `consteval`, header `macro_kit.h`):
  - `bool touching(std::meta::token a, std::meta::token b)` - both have a location, same file, `mx::__token_end(a)` equals `mx::__token_begin(b)` (file, line, column); a token without a location never touches.
  - `std::string spelling(std::meta::token t)` - `std::meta::stringize(t)`.
  - `bool is_name(std::meta::token t)` - identifier or keyword.
  - `std::size_t read_dashed_name(std::meta::token_sequence ts, std::size_t i, std::string& out)` - reads a name at `i` joined with touching `-` and names; returns the index after it; `out` gets `data-id`.
  - `std::size_t edit_distance(std::string_view, std::string_view)` and `std::string_view closest(std::string_view name, std::span<const std::string_view> candidates)` - empty when none is within `max(1, name.size() / 3)`.
  - `bool completing(std::meta::token_sequence ts)` - some token satisfies `mx::__is_completion`.
  - `std::optional<std::string> string_value(std::meta::token t)` - decoded value of a narrow string literal (escapes `\n \t \r \0 \\ \" \' \xHH`, raw strings `R"d(...)d"`); `nullopt` for other tokens.
  - `std::optional<double> number_value(std::meta::token t)` and `std::optional<long long> integer_value(std::meta::token t)` - decimal literals with optional fraction and exponent; `nullopt` for a pp-number with letters (`4ac`).
  - `std::string quote(std::string_view text)` - a C++ string-literal spelling with escapes.
- Produces: `clang/test/Reflection/macro-examples/Inputs/gen_large.py <example> <count>` prints a complete `.cpp` to stdout (subcommands added by each example task).
- Produces: CMake helper `add_macro_example(<name>)` building `demo/<name>.cpp` into `demo_<name>` and registering it with CTest.

- [ ] **Step 1: Write the failing test** `macro-kit.pass.cpp`. A probe macro `__macro kit(std::meta::token_sequence ts)` evaluates helpers on its tokens and returns `^^{ \(result) }`. Assertions (all `static_assert`):
  - `touching` true for `data-id`, false for `data - id`.
  - `read_dashed_name` on `aria-label x` gives `"aria-label"` and index 3.
  - `closest("lu", {"ul","li","div"}) == "ul"`; `closest("xyz", {"ul"}) == ""`; `edit_distance("kitten","sitting") == 3`.
  - `string_value` of `"a\"b\n"` is `a"b` + newline; of `R"x(a)b)x"` is `a)b`; of `name` is `nullopt`.
  - `number_value` of `9.81` is `9.81`, of `1e3` is `1000`, of `4ac` is `nullopt`; `integer_value` of `42` is `42`.
  - `quote("a\"b")` is `"\"a\\\"b\""`.
- [ ] **Step 2: Run it** - FAIL: `macro_kit.h` not found.
- [ ] **Step 3: Implement** `macro_kit.h`.
- [ ] **Step 4: Run it** - PASS.
- [ ] **Step 5: Examples build.** `CMakeLists.txt`: `project(cxx29_macro_examples CXX)`, require the compiler to be the fork's clang (`CMAKE_CXX_COMPILER_ID` Clang and a `-std=c++29` check), compile flags `-std=c++29 -stdlib=libc++`, link flags `-stdlib=libc++ -Wl,-rpath,<toolchain>/lib/x86_64-unknown-linux-gnu` (toolchain = directory above the compiler's `bin`), `include_directories(include)`, `FetchContent_Declare(lyra GIT_REPOSITORY https://github.com/bfgroup/Lyra GIT_TAG 4186a07f52392aaac31726c64c574d3496cdc13a)`, `enable_testing()`, `add_macro_example(name)`. `demo/hello_kit.cpp` prints one `macro_kit` result. Run the examples-build command - builds; `ctest` passes 1 test. If `clang-cxx29-local/include` is stale, run `nice ninja -C build-libcxx -j6 cxx-test-depends` first.
- [ ] **Step 6: Generator skeleton** `gen_large.py` with an argument parser and no subcommands yet; `README.md` with the eleven-row table (macro, modelled on, produces, demo command) filled in as tasks land.
- [ ] **Step 7: Commit** `[examples] Scaffolding for the expression-macro example suite`.

---

### The example-task pattern (Tasks 4-14)

Every example task has these steps; the task sections below give only the
specifics (interfaces, cases, messages, completion, roles, replay, size, gaps).

- [ ] **A. Write the failing tests:**
  - `libcxx/test/std/experimental/token-injection/examples/<name>.pass.cpp`: the **run cases** (values at run time, produced types by `static_assert`).
  - `clang/test/Reflection/macro-examples/<name>.cpp`: RUN lines for `-verify` (every **diagnostics** row, with `expected-error`/`-warning`/`-note` at the stated token), `-fdiagnostics-parseable-fixits` piped to FileCheck `FIXIT` (every fix-it), `-Rmacro-role` piped to FileCheck `ROLE` (every **roles** row, by kind number), the **expansion** RUN (`-Xclang -ast-dump -Xclang -ast-dump-filter=<function>` piped to FileCheck `AST`, checking the node kinds the first run case expands to under `CXXMacroInvocationExpr`, as the design requires one expansion check per kind of result), one `-Xclang -code-completion-at=%s:L:C` RUN per **completion** row piped to FileCheck (`remark: macro completion kind=K label=L`, plus a `-NOT` line for each "never" item), a **failure** RUN (`-Rmacro-role` on the first diagnostics row, FileCheck `FAILROLE` recording what is reported today: no roles, the K2 "before" picture), at least one completion RUN even for an example with no candidates of its own (the completion parse must not fail or report a macro error), and the **large input** RUN: `%python %S/Inputs/gen_large.py <name> <count> > %t.cpp` then `%clang ... -fsyntax-only %t.cpp` with default `-fconstexpr-steps` and no diagnostics.
- [ ] **B. Run them** - FAIL: the header does not exist.
- [ ] **C. Implement** `cxx26/examples/macros/include/<name>.h` (and the generator subcommand).
- [ ] **D. Run them** - PASS (clang lit and libc++ commands from Global Constraints).
- [ ] **E. Replay scenario** `cxx26/dev/clangd-replay/scenarios/example-<name>/`: semantic tokens (`textDocument/semanticTokens/full`, `"legend": true`), the completion points (blink items), and diagnostics, with the **replay** expectations; every `never-contain` paired with a `must-contain` on the same step. Run the replay command - the scenario PASSes, no FAIL.
- [ ] **F. Demo** `cxx26/examples/macros/demo/<name>.cpp` printing the result; add `add_macro_example(<name>)`; run the examples-build command - PASS.
- [ ] **G. Gaps.** For each **gaps** item (and anything else today's API cannot do): if a K item covers it, `gh issue comment <that K item's slice issue> -R spwn02/clang-cxx26` confirming it with example, input, what happens today; otherwise file a new issue (label `cxx29`, no milestone, as epic #533) and link it from the epic. Note each on the slice-0 issue.
- [ ] **H. Commit** `[examples] <name>!: <one line>`; update the README row.

---

### Task 4: `bitflags!`

**Interfaces:** `__macro bitflags(std::meta::token_sequence ts)`, declaration position: `bitflags!(Name : UnderlyingType { flag = expr, ... });`. Produces `struct Name` with `using underlying_type = UnderlyingType;`, `constexpr underlying_type bits() const`, `constexpr bool contains(Name) const`, `constexpr bool empty() const`, operators `| & ^ ~` (`~` masked to the union of declared single-bit flags) and `==`; each flag is `Name::flag`, a constant of type `Name` usable in constant expressions (declared `static const Name flag;` in the class and defined `inline constexpr Name Name::flag{...};` after it, because a class cannot hold a `constexpr` member of its own incomplete type); value expressions name earlier flags by their bare names (`all = read | write | exec`), so they are evaluated in a scope where each flag name is its `underlying_type` value; `std::formatter<Name>` prints set single-bit flag names in declaration order joined by `" | "`, leftover bits as `0x..` hex, zero as `(empty)`. Value checks are injected `static_assert`s whose condition starts with the user's value tokens, so they are reported there.

**Run cases** (with `bitflags!(permissions : std::uint8_t { read = 1 << 0, write = 1 << 1, exec = 1 << 2, all = read | write | exec, });`):
- `sizeof(permissions) == 1`; `std::is_same_v<permissions::underlying_type, std::uint8_t>`
- `(permissions::read | permissions::write).contains(permissions::write)`; `!permissions::read.contains(permissions::exec)`
- `(~permissions::read) == (permissions::write | permissions::exec)`
- `std::format("{}", permissions::read | permissions::exec) == "read | exec"`; `std::format("{}", permissions::all) == "read | write | exec"`; `std::format("{}", permissions{}) == "(empty)"`
- empty input: `bitflags!(nothing : std::uint8_t {});` compiles, `std::format("{}", nothing{}) == "(empty)"`

**Diagnostics:**

| Input | Message | At | Fix-it |
|---|---|---|---|
| `big = 1 << 9` with `std::uint8_t` | `flag value does not fit in the underlying type` (static_assert) | first value token | - |
| two flags `a = 1`, `b = 1` (single bits) | `flag 'b' has the same value as another single-bit flag` (static_assert) | `b`'s first value token | - |
| `read = 1, read = 2` | `duplicate flag 'read'` + note `first declared here` | second `read` / first `read` | - |
| `read 1` | `expected '=' after flag name` | `read` | insert ` =` after `read` |
| `bitflags!(p { a = 1 })` | `expected ':' and an underlying type after the name` | `p` | - |

**Completion:** none of its own; a completion token in a value is injected (C++ completion of `read` in `all = re|`: FileCheck sees no macro candidates and the parse does not fail).

**Roles:** each flag name: `enum_constant` (11) with modifiers declaration|readonly (17).

**Replay:** flag names carry `enumMember` with `declaration` and `readonly`; hover on `permissions::read` in user code shows the declaration; no diagnostics for the valid file.

**Large input:** 64 flags on `std::uint64_t`.

**Gaps:** errors only through `static_assert` text (no "did you mean", no notes); a duplicate-flag error removes the whole type, later uses cascade (K11).

### Task 5: `qty!`

**Interfaces:** `__macro qty(std::meta::token_sequence ts)`. Support namespace `units`: `template <int L, int M, int T> struct dim {};`, `template <class D> struct quantity { double value; };` with `+ -` (same `D`), `* /` (dims add/subtract); `struct unit { std::string_view symbol, name, doc; double scale; int L, M, T; };` and `inline constexpr unit` objects with doc comments: `m` (metre, 1), `km` (1000), `cm` (0.01), `mm` (0.001), `s` (second, 1), `ms` (0.001), `min` (60), `h` (3600), `kg` (kilogram, 1), `g` (0.001), `N` (newton, 1, L1 M1 T-2), `Hz` (hertz, 1, T-1). The macro finds units by reflection over `members_of(^^units)` (variables of type `const unit`). Grammar: terms joined by `+`/`-`; term = number then unit expression (`unit (^ integer)?` joined by `*`, `/` or juxtaposition); a term without units is dimensionless. Output: `units::quantity<units::dim<L,M,T>>{<literal>}` with the value scaled to SI and computed in the macro, plus one anchor `(void)units::<unit token>;` per unit token so valid expansions give hover and go-to-definition today (a do expression wraps them).

**Run cases:**
- `std::is_same_v<decltype(qty!(9.81 m/s^2)), units::quantity<units::dim<1,0,-2>>>` and `.value == 9.81`
- `qty!(3 km + 200 m).value == 3200.0`; `qty!(90 min).value == 5400.0`; `qty!(5 g).value == 0.005`
- `std::is_same_v<decltype(qty!(1 N)), units::quantity<units::dim<1,1,-2>>>`; `qty!(2 Hz).value == 2.0` with `dim<0,0,-1>`
- `qty!(3)` is `quantity<dim<0,0,0>>{3.0}`
- empty input `qty!()`: invocation error `qty! expects a quantity, such as 3 km`

**Diagnostics:**

| Input | Message | At | Fix-it |
|---|---|---|---|
| `qty!(3 mtr)` | `unknown unit 'mtr'; did you mean 'm'?` | `mtr` | replace with `m` |
| `qty!(3 km + 2 s)` | `cannot add length and time` | `+` | - |
| (same) | note `'3 km' is length` over `3 km`; note `'2 s' is time` over `2 s` | ranges (Task 1) | - |
| `qty!(3 km - 2 s)` | `cannot subtract time from length` | `-` | - |
| `qty!(3 m^x)` | `exponent must be an integer` | `x` | - |
| `qty!(km)` | `expected a number before unit 'km'` | `km` | - |

Dimension names: length, mass, time, velocity (L1 T-1), acceleration (L1 T-2), force (L1 M1 T-2), frequency (T-1), area (L2), volume (L3), dimensionless; otherwise `L^a M^b T^c` with zero terms left out.

**Completion:** `qty!(3 |)` and `qty!(3 k|)`: every unit symbol, kind value (7), detail = name, documentation = doc; `never` a C++ keyword.

**Roles:** unit tokens `type` (13); `+ - * / ^` `operator_` (20).

**Replay:** units highlighted as `type`; completion after `3 ` lists `km` and `ms`; hover on `km` in a valid invocation shows the `units::km` documentation (anchor); the dimension error shows two related notes.

**Large input:** 200 terms of one dimension.

**Gaps:** unit hover disappears while another unit in the same invocation is wrong (K2/K3); notes cannot point at the C++ unit declarations (K8).

### Task 6: `json!`

**Interfaces:** `__macro json(std::meta::token_sequence ts)`; top level is an object `{...}` or an array `[...]`. Values: integer literal -> `std::int64_t`, floating literal -> `double`, string literal -> `std::string_view`, `true`/`false` -> `bool`, `null` -> `std::nullptr_t`, object -> a struct generated for this invocation (one member per key, in order), array -> `std::array<T, N>` when all elements have one type, else `std::tuple<...>` (arrays of objects are tuples), anything else -> a C++ expression up to the next `,` at depth 0, member type `std::decay_t<decltype((expr))>`. Keys map to member names with `-` and space turned into `_`; every member carries the annotation `[[=json_lib::key{"<original key>"}]]`. Expansion shape: a do expression declaring the structs and returning the value (checked 2026-12-13 to work, including nested anonymous struct members). Support: `struct json_lib::key { std::string_view name; };`, `template <class T> std::string json_lib::dump(const T&)`: compact JSON by reflection over members (original key from the annotation), strings escaped (`"` `\\` and control characters as `\u00XX`), doubles via `std::format("{}")`, `nullptr` as `null`.

**Run cases** (with `std::string cert_path = "/etc/c.pem";`):
- `auto cfg = json!({ "port": 8080, "hosts": ["alpha", "beta"], "tls": { "enabled": true, "cert": cert_path }, "content-type": "text/html" });`
- `cfg.port == 8080` and `std::is_same_v<decltype(cfg.port), std::int64_t>`; `std::is_same_v<decltype(cfg.hosts), std::array<std::string_view, 2>>` and `cfg.hosts[1] == "beta"`; `cfg.tls.enabled`; `cfg.tls.cert == "/etc/c.pem"` with type `std::string`; `cfg.content_type == "text/html"`
- `json_lib::dump(cfg) == R"({"port":8080,"hosts":["alpha","beta"],"tls":{"enabled":true,"cert":"/etc/c.pem"},"content-type":"text/html"})"`
- `json!({"mix": [1, "a", true]}).mix` has type `std::tuple<std::int64_t, std::string_view, bool>`; `json!([1, 2, 3])` is `std::array<std::int64_t, 3>`; `json!({"n": null}).n` is `std::nullptr_t`
- non-ASCII: `json_lib::dump(json!({"name": "Zoë"})) == R"({"name":"Zoë"})"`
- empty: `json_lib::dump(json!({})) == "{}"`; `json!()` is the invocation error `json! expects an object or an array`

**Diagnostics:**

| Input | Message | At | Fix-it |
|---|---|---|---|
| `{"a": 1, "a": 2}` | `duplicate key "a"` + note `first defined here` | second key / first key | - |
| `{"a": 1,}` | warning `trailing comma is not allowed in JSON` | `,` | remove `,` |
| `{"a" 1}` | `expected ':' after key` | `"a"` | insert `:` after `"a"` |
| `{a: 1}` | `object key must be a string literal` | `a` | replace with `"a"` |
| `{"1st": 1}` | `key "1st" cannot be used as a member name` | `"1st"` | - |
| `{"a-b": 1, "a_b": 2}` | `keys "a-b" and "a_b" both map to member 'a_b'` + note `other key here` | second / first | - |

**Completion:** a completion token in a value expression is injected: `json!({"n": cert_pa|})` gives the C++ candidate `cert_path` (FileCheck `COMPLETION: cert_path`); no macro candidates.

**Roles:** keys `field` (6). `true`/`false`/`null` as keywords and numbers as numbers need K1 (slice 1).

**Replay:** keys highlighted as `property`; completion inside a value offers `cert_path`; `cfg.` offers `port`, `hosts`, `tls`, `content_type` (C++ completion on the generated struct); the duplicate key shows its note.

**Large input:** an object with 300 keys, 3 levels of nesting.

**Gaps:** go-to-definition on `cfg.port` lands on the invocation, not on `"port"`, and renaming the member cannot edit the key (K5/K6).

### Task 7: `html!`

**Interfaces:** `__macro html(std::meta::token_sequence ts)` returning a prvalue `std::string`. Support namespace `html_lib`: `struct tag_info { std::string_view name, doc; bool is_void; };`, `struct attr_info { std::string_view name, doc; std::string_view tags; };` (`tags` empty for global attributes), tables `html_lib::tags` and `html_lib::attrs`, one documented `inline constexpr` object per tag in `html_lib::tag` (for anchors; no C++-keyword tags), `void html_lib::append_escaped(std::string&, const T&)` (formats with `std::format("{}")`, escapes `&`->`&amp;`, `<`->`&lt;`, `>`->`&gt;`, `"`->`&quot;`, `'`->`&#39;`). Tags at least: html head body title meta link div span p a img br hr ul ol li h1 h2 h3 table tr td th form input button label select option textarea pre code em strong. Global attributes: class id style title lang dir hidden tabindex; per tag: a href target rel; img src alt width height; input type name value placeholder disabled checked; form action method; label for; button type disabled; meta charset name content; link rel href; td/th colspan rowspan. `data-*` and `aria-*` always allowed. Output: fixed markup escaped and folded at compile time; void elements print as `<br>`; boolean attributes print as ` disabled`; attribute order kept; adjacent text literals concatenated. Valid expansions add anchors `(void)html_lib::tag::<name>;` per tag token.

**Run cases** (with `std::string name = "Ann & Bob";`):
- `html!(<ul class="items" data-count={ items.size() }><li>"Tom's page"</li><li class="active">{ name }</li><br/></ul>) == R"(<ul class="items" data-count="2"><li>Tom&#39;s page</li><li class="active">Ann &amp; Bob</li><br></ul>)"` with `std::vector<int> items{1, 2}`
- text is always escaped: `html!(<p>"&amp;"</p>) == "<p>&amp;amp;</p>"`
- attribute hole: `html!(<a href={ url }>"x"</a>)` with `url = "a?b=1&c=\"2\""` gives `<a href="a?b=1&amp;c=&quot;2&quot;">x</a>`
- `html!(<input type="checkbox" disabled/>) == R"(<input type="checkbox" disabled>)"`; `html!(<div data-id="7" aria-label="L"></div>) == R"(<div data-id="7" aria-label="L"></div>)"`
- non-ASCII: `html!(<p>"Größe ✓"</p>) == "<p>Größe ✓</p>"`
- empty: `html!() == ""`

**Diagnostics:**

| Input | Message | At | Fix-it |
|---|---|---|---|
| `<lu></lu>` | `unknown tag 'lu'; did you mean 'ul'?` | `lu` (start) | replace with `ul` |
| `<a hreff="x"></a>` | warning `unknown attribute 'hreff' for <a>; did you mean 'href'?` | `hreff` | replace with `href` |
| `<ul></ol>` | `end tag </ol> does not match <ul>` + note `element opened here` | `ol` / `ul` | replace `ol` with `ul` |
| `<ul><li>"a"</li>` | `element <ul> is not closed` | `ul` | insert `</ul>` after the last token |
| `<ul><li></ul>` | `element <li> is not closed` | `li` | insert `</li>` before `</ul>` |
| `</p>` | `end tag </p> has no open element` | `p` | remove `</p>` |
| `<p><br>"x"</br></p>` | `void element <br> has no end tag` | `br` in `</br>` | remove `</br>` |
| `<p class=x></p>` | `attribute value must be a string literal or { expression }` | `x` | replace with `"x"` |
| `<p class="a" class="b"></p>` | `duplicate attribute 'class'` + note `first given here` | second / first `class` | remove ` class="b"` |
| `<p>Hello world</p>` | `text must be a string literal` | `Hello` through `world` (range) | replace with `"Hello world"` |

**Completion:** `html!(<d|)`: `div` (class_ 3), never `href`; `html!(<a h|)`: `href` (property 2), never `src`; `html!(<ul></|)`: `ul` offered; `html!(<p>{ na| }</p>)`: C++ candidate `name`, no macro candidates.

**Roles:** tag names `class_` (8); attribute names `field` (6); `<` `>` `/` `bracket` (21); `=` `operator_` (20).

**Replay:** tags `class`, attributes `property`; completion lists after `<` and inside a start tag; hover on `ul` shows the `html_lib::tag::ul` documentation; the mismatch error has its related note; a half-typed `<ul><li` (with `)` present) still offers attribute completion (completion practice).

**Large input:** 300 elements, depth 5, 50 holes.

**Gaps:** while any markup error exists, tag highlighting and hole C++ features disappear (K2, K11); `class` and `for` attributes have no hover (K3); end tag go-to-definition (K4).

### Task 8: `format!` and `println!`

**Interfaces:** `__macro format(std::meta::token_sequence ts)` -> `std::format(...)`; `__macro println(std::meta::token_sequence ts)` -> `std::println(...)`; one shared parser in the same header `format.h`. Input: a narrow string literal (raw allowed), then `, expr` positional arguments and `, name = expr` named arguments. Placeholders: `{}`, `{N}`, `{name}`, `{a.b}` (member path), each with optional `:spec`; `{{`/`}}` literal. Rewriting: arguments are numbered positional first, then named, then captures (each capture name once); every placeholder becomes `{index[:spec]}` so each expression is evaluated exactly once; a named argument wins over a capture of the same name; specs are `std::format`'s.

**Run cases** (`std::string name = "Ann"; double total = 12.5; int count = 3, x = 2;`):
- `format!("Hello {name}, you owe {total:.2f} ({count} items)") == "Hello Ann, you owe 12.50 (3 items)"`
- `format!("{0} + {0} = {1}", x, 2 * x) == "2 + 2 = 4"`; `format!("{} {}", 1, 2) == "1 2"`
- `format!("{n} new {kind}", n = 5, kind = std::string("mails")) == "5 new mails"`
- `format!("{{{count}}}") == "{3}"`; Rust's debug spec passes through as C++'s: `format!("{name:?}") == "\"Ann\""`; `struct U { std::string name; } u{"Bo"}; format!("{u.name}") == "Bo"`
- once: `int calls = 0; auto f = [&] { return ++calls; }; format!("{0}{0}", f()) == "11" && calls == 1`
- template: `template <class T> std::string show(T v) { return format!("<{v}>"); }` then `show(5) == "<5>"` and `show(std::string("s")) == "<s>"`
- non-ASCII: `format!("Größe: {count} ✓") == "Größe: 3 ✓"`
- nested in `html!`: `html!(<p>{ format!("{count} items") }</p>) == "<p>3 items</p>"`
- G1: in a scope with `using namespace std;`, `format!("{count}") == "3"` and `format("{}", count) == "3"`
- empty: `format!("") == ""`; `format!()` is the invocation error `format! expects a format string`
- `println!`: `libcxx/test/std/experimental/token-injection/examples/println.sh.cpp`: `// RUN: %{build}` then `// RUN: %{exec} %t.exe | grep -F 'Ann has 3 new mails'` for `println!("{name} has {count} new {kind}", kind = "mails");`

**Diagnostics** (slice 0 points at the whole string token):

| Input | Message | At | Fix-it |
|---|---|---|---|
| `format!("a { b")` | `unmatched '{' in format string` | string | replace string with `"a {{ b"` |
| `format!("a } b")` | `unmatched '}' in format string` | string | replace string with `"a }} b"` |
| `format!("{1x}")` | `invalid argument name '1x' in format string` | string | - |
| `format!("{2}", a, b)` | `positional argument {2} is out of range (2 arguments given)` | string | - |
| `format!("{a}", a = 1, b = 2)` | warning `named argument 'b' is never used` | `b` | remove `, b = 2` |
| `format!("x", 1)` | warning `positional argument is never used` | `1` | remove `, 1` |
| `format!(name)` | `format! expects a string literal first` | `name` | - |

**Completion:** `format!("{} ", cou|)`: C++ candidate `count` (argument injected); inside the string none (K7).

**Roles:** named-argument names `parameter` (2).

**Replay:** completion in an argument lists `count`; the unmatched-brace quick fix replaces the string; named argument highlighted as `parameter`.

**Large input:** 100 captures in one string.

**Gaps:** errors cannot point at the brace inside the string; captured names are not navigable or renameable and an undeclared capture is reported at the invocation (K5/K6); no completion inside `{na|}` (K7).

### Task 9: `tex!`

**Interfaces:** `__macro tex(std::meta::token_sequence ts)` returning a `double` expression. Subset (design, owner 2026-12-13): numbers; single-letter variables, subscripts `x_i`, `x_1`, `x_{i+1}` meaning `x[i]`; Greek-letter variables meaning the C++ variable of that name (`\alpha` is `alpha`): `alpha beta gamma delta epsilon zeta eta theta iota kappa lambda mu nu xi rho sigma tau phi chi psi omega` (lower case; `\upsilon` is left out because `\u` draws `-Wunicode`, G2; `\pi` is the constant); `+ - \cdot \times /`, `\frac{a}{b}`, `^` with an integer exponent (`2^{-1}`), `\sqrt{x}`, `( )` and `\left( \right)`, `\pi`, implicit multiplication of adjacent factors (`4ac` is `4*a*c`, `2a`, `ab`). Constant sub-trees are evaluated in the macro body (with `std::sqrt`) and emitted as literals; variables become `static_cast<double>(<name>)`; integer powers expand to repeated multiplication (negative: `1.0 / (...)`). A variable written as its own token is injected as the user's token; a letter split out of a numeric token (`a` in `4ac`) is made with `std::meta::id` (no location).

**Run cases** (`double a = 1, b = -3, c = 2, d = 2, alpha = 2, beta = 3; double x[3] = {1, 2, 4}; int i = 1;`):
- `constexpr double phi = tex!(\frac{1 + \sqrt{5}}{2}); static_assert(phi == (1 + std::sqrt(5.0)) / 2);`
- `constexpr double v = tex!(\frac{4}{3} \pi \cdot 2^3); static_assert(v == 4.0 / 3.0 * std::numbers::pi * 8);`
- `tex!(\frac{-b + \sqrt{b^2 - 4ac}}{2a}) == 2.0`; `tex!(\frac{\pi}{4} d^2) == std::numbers::pi`
- `tex!(2a) == 2.0`; `tex!(\alpha \cdot \beta) == 6.0`; `tex!(x_i + x_{i+1}) == 6.0`; `tex!(2^{-1}) == 0.5`
- `std::is_same_v<decltype(tex!(a + 1)), double>`
- empty: `tex!()` is the invocation error `tex! expects a formula`
- constant folding, clang lit: `-Xclang -ast-dump` of `constexpr double phi = tex!(\frac{1 + \sqrt{5}}{2});` FileCheck shows a `FloatingLiteral` and no `CallExpr` under `phi`'s initializer.

**Diagnostics:**

| Input | Message | At | Fix-it |
|---|---|---|---|
| `\farc{1}{2}` | `unknown command '\farc'; did you mean '\frac'?` | `\` through `farc` | replace with `\frac` |
| `\frac{1}` | `\frac expects 2 arguments` | `\` through `frac` | insert `{}` after `{1}` |
| `1 +` | `expected an operand after '+'` | `+` | - |
| `x^y` | `exponent must be an integer` | `y` | - |
| `\frac{1}{0}` | `division by zero` | `{0}` range | - |
| `\sqrt{-4}` | `square root of a negative number` | `{-4}` range | - |
| `\sqrt{2` | the compiler's `expected '}'` (the macro never runs; the design's "unbalanced braces" note is out of reach) | end of the invocation | - |
| `\upsilon` | warning `-Wunicode` from the lexer, then `unknown command` (G2, recorded as it is) | `\u` | - |

**Completion:** `tex!(\fr|)`: `frac` (keyword 6) with documentation, `sqrt`, `pi`, `alpha`, never `sin`.

**Roles:** `\` + command name (two-token role) `macro` (18).

**Replay:** commands highlighted as `macro`; completion after `\`; a standalone variable `b` is a real reference (hover shows `double b`).

**Large input:** 200 terms with 50 variables.

**Gaps:** split letters (`a` in `4ac`) are not navigable and an undeclared one is reported at the invocation (K5/K6); no formula hover (K9); `\frac` completion inserts only `frac` (K10); `\u`/`\U`/`\N` commands warn (G2, no slice owns it yet: file it).

### Task 10: `sql!`

**Interfaces:** `template <std::meta::info Schema> __macro sql(std::meta::token_sequence q)`, invoked `sql!<^^shop>(...)`. Tables: class types among `members_of(Schema)`; columns: non-static data members. Grammar (keywords case-insensitive): `SELECT (* | [alias.]col, ...) FROM table [AS alias] [WHERE pred] [ORDER BY [alias.]col [ASC | DESC]]`; `pred` = comparisons `= <> < <= > >=` of column, literal (integer, floating, string) or `{expr}` parameter, joined by `AND`, `OR`, `NOT`, parentheses. ADT (namespace `sql_lib`): `template <auto... Ms> struct columns {};`, `template <class T> struct from {};`, `template <auto M> struct col {};`, `template <class T> struct param { T value; };`, `template <class T> struct lit { T value; };` (string literals as `std::string_view`), `eq ne lt le gt ge and_ or_` as `template <class L, class R> struct X { L lhs; R rhs; };`, `template <class E> struct not_ { E e; };`, `template <class P> struct where { P pred; };`, `struct no_where {};`, `template <auto M, bool Desc> struct order_by {};`, `struct no_order {};`, `template <class Cols, class From, class Where, class Order> struct select { Where where; using row = std::tuple<selected member types...>; std::vector<row> run(std::span<const Table>) const; std::string to_string() const; };`. `to_string` format: keywords upper case, unqualified column names, parameters as `?`, string literals single-quoted, each comparison under `AND`/`OR` parenthesized. Valid expansions inject anchors `(void)&Table::col;` per column token, so hover, go-to-definition and member rename work today.

**Run cases** (`namespace shop { struct users { std::string name; int age; std::string email; }; struct orders { int id; std::string user; double total; }; }`, `int min_age = 18;`):
- `auto q = sql!<^^shop>(SELECT u.name, u.age FROM users AS u WHERE u.age > {min_age} AND u.name <> "root");`
- `std::is_same_v<decltype(q)::row, std::tuple<std::string, int>>`
- `std::is_same_v<decltype(q), sql_lib::select<sql_lib::columns<&shop::users::name, &shop::users::age>, sql_lib::from<shop::users>, sql_lib::where<sql_lib::and_<sql_lib::gt<sql_lib::col<&shop::users::age>, sql_lib::param<int>>, sql_lib::ne<sql_lib::col<&shop::users::name>, sql_lib::lit<std::string_view>>>>, sql_lib::no_order>>`
- rows `{{"root", 40, "r@x"}, {"ann", 30, "a@x"}, {"bob", 17, "b@x"}}`: `q.run(rows) == std::vector<decltype(q)::row>{{"ann", 30}}`
- `q.to_string() == "SELECT name, age FROM users WHERE (age > ?) AND (name <> 'root')"`
- `sql!<^^shop>(SELECT * FROM orders ORDER BY total DESC)` over three orders returns them by descending `total`; its row is `std::tuple<int, std::string, double>`
- empty: `sql!<^^shop>()` is the invocation error `sql! expects a query`

**Diagnostics:**

| Input | Message | At | Fix-it |
|---|---|---|---|
| `SELECT name FROM user` | `unknown table 'user'; did you mean 'users'?` | `user` | replace with `users` |
| `SELECT agee FROM users` | `unknown column 'agee' in 'users'; did you mean 'age'?` | `agee` | replace with `age` |
| `SELECT v.name FROM users AS u` | `unknown alias 'v'` | `v` | replace with `u` |
| `... WHERE age = "x"` | `cannot compare column 'age' of type 'int' with a string literal` + note `column 'age' declared as 'int'` | `"x"` / `age` | - |
| `SELECT name users` | `expected FROM clause` | `users` | insert `FROM ` before `users` |

Plan call: the subset has one table per query (no joins), so the design's "ambiguous column" error has no input in slice 0; the type-mismatch note carries the "note at a C++ declaration" case (K8) instead.

**Completion:** `SELECT | FROM users` and `SELECT u.| FROM users AS u`: `name`, `age`, `email` (field 4), never `total` (columns of the table named after the cursor); `SELECT name FROM |`: `users`, `orders` (class_ 3); keywords `WHERE`, `ORDER` (keyword 6) after a complete `FROM` clause.

**Roles:** keywords `macro` (18); tables `class_` (8); columns `field` (6); aliases `variable` (0).

**Replay:** columns highlighted as `property` and hover shows `int age` (anchor); renaming `shop::users::age` in the file edits the query token (anchor reference); completion after `SELECT ` uses the following `FROM`.

**Large input:** a WHERE clause of 100 comparisons.

**Gaps:** column hover and rename-through stop while the query has an error (K2/K3); the type-mismatch note cannot point at the C++ declaration (K8); the alias `u` has no go-to-definition to `AS u` (K4).

### Task 11: `regex!`

**Interfaces:** `__macro regex(std::meta::token_sequence ts)` taking one narrow string literal (raw allowed). Support namespace `regex_lib`: `constexpr bool is_digit(char)`, `is_word(char)` (`[A-Za-z0-9_]`), `is_space(char)` (` \t\n\r\f\v`), the class tests the generated matchers call. Subset: literals, `.`, `[...]`/`[^...]` with ranges, `\d \w \s \D \W \S`, escaped metacharacters, `( )`, `(?<name> )`, `(?: )`, `|`, `* + ? {n} {n,} {n,m}` (greedy), `^ $`, `\k<name>`. Output: an object of a type generated for the invocation with `std::optional<R> match(std::string_view) const` (whole input) and `std::optional<R> search(std::string_view) const` (first match), `R` a struct with `std::string_view whole` and one `std::string_view` per named group (empty if the group did not take part). The matcher is generated C++ for this pattern (backtracking where needed); no pattern string is interpreted at run time.

**Run cases:** for each pattern and input below, `regex!(P).match(s).has_value()` and every named group equal the result of `std::regex_match` with `std::regex(Q, std::regex::ECMAScript)`, where `Q` is `P` with `(?<name>` written `(` and `\k<name>` written `\N` (libc++'s ECMAScript grammar has no named groups; groups compared by index). Pairs `P` / `Q`: `R"((?<year>\d{4})-(?<month>\d{2})-(?<day>\d{2}))"` / `R"((\d{4})-(\d{2})-(\d{2}))"`; `R"((?<x>a+)-\k<x>)"` / `R"((a+)-\1)"`; and `"a(b|c)*d"`, `R"(^\w+@\w+\.com$)"`, `"[^0-9]{2,3}"` unchanged; inputs `"2026-12-13"`, `"abcbd"`, `"ad"`, `"a@b.com"`, `"aa-aa"`, `"aa-a"`, `"xyz"`, `"x1"`, `""`. Plus `regex!(R"((?<year>\d{4}))").search("in 2026!")->year == "2026"`; `regex!("")` matches `""`; `regex!()` is the invocation error `regex! expects a pattern string`.

**Diagnostics** (slice 0 points at the string token):

| Input | Message | Fix-it |
|---|---|---|
| `"(ab"` | `unbalanced '(' in pattern` | - |
| `"*a"` | `nothing to repeat before '*'` | - |
| `R"(\q)"` | `unknown escape '\q'` | - |
| `R"((?<y>a)(?<y>b))"` | `duplicate group name 'y'` | - |
| `R"((?<year>a)\k<yeer>)"` | `unknown group name 'yeer'; did you mean 'year'?` | replace the string with the corrected pattern |

**Completion:** none (K7).

**Roles:** none in slice 0 (K1, K5).

**Replay:** diagnostics on the string; `m->year` completion after `m->` lists `year`, `month`, `day`, `whole` (C++ completion on the generated struct).

**Large input:** a 200-character pattern with 20 groups.

**Gaps:** errors cannot point at the character; group members are declared with no source position, so go-to-definition and rename cannot reach the pattern (K5/K6); `\k<year>` has no link to its group (K4).

### Task 12: `grammar!`

**Interfaces:** `__macro grammar(std::meta::token_sequence ts)`, declaration position: `grammar!(ns { rule = expr; ... });`. PEG subset: sequence (juxtaposition), ordered choice `/`, `* + ?`, `( )`, string literals, character classes `['0'-'9']` and sets `['+' '-']`, rule references. The first rule is the start rule. Output in `namespace ns`: forward declarations of every rule struct, then the structs in dependency order, each `struct <rule> { <T> value; std::string_view text; };` where `<T>` is: sequence -> `std::tuple<...>` of its parts, choice -> `std::variant<...>`, `*`/`+` -> `std::vector<...>`, `?` -> `std::optional<...>`, literal or class -> `std::string_view`, a reference from rule S to rule R -> `std::unique_ptr<R>` when R can reach S (the reference closes a cycle, the design's indirection), else `R`; and `std::optional<rule> parse_<rule>(std::string_view)` per rule (whole input must match). Plan call: the design's "a sequence is a struct of its parts" is a `std::tuple` inside the rule's struct, so no member names are invented for unnamed parts. The rule name tokens are the user's tokens (the struct declarations and every reference to them), so navigation and rename work through injection.

**Run cases** (the calc grammar of the design, with `number = ['0'-'9']+;`):
- `auto t = calc::parse_expr("1+2*3"); t.has_value() && t->text == "1+2*3"`
- `std::get<1>(t->value).size() == 1` (one `+ term`) and the second term's `text == "2*3"`
- `calc::parse_expr("(1+2)*3").has_value()`; `!calc::parse_expr("1+").has_value()`; `!calc::parse_expr("").has_value()`
- `std::is_same_v<decltype(calc::factor::value), std::variant<calc::number, std::tuple<std::string_view, std::unique_ptr<calc::expr>, std::string_view>>>` (`number` cannot reach `factor`; `expr` can)
- `std::is_same_v<decltype(calc::number::value), std::vector<std::string_view>>`
- empty: `grammar!(g {});` is the error `grammar! needs at least one rule` at `g`

**Diagnostics:**

| Input | Message | At | Fix-it |
|---|---|---|---|
| `expr = trem;` with rule `term` | `undefined rule 'trem'; did you mean 'term'?` | `trem` | replace with `term` |
| `a = "x"; a = "y";` | `duplicate rule 'a'` + note `first defined here` | second `a` / first `a` | - |
| `a = b "x"; b = a "y";` | `left recursion: 'a' can reach itself without consuming input` + note `through 'b'` | the use of `a` in `b` / `b`'s definition | - |
| `s = "x"; unused = "y";` | warning `rule 'unused' is never used` | `unused` | - |
| `a "x";` | `expected '=' after rule name` | `a` | insert ` =` after `a` |

**Completion:** in a rule body `expr = te|`: `term`, `factor`, `number` (class_ 3).

**Roles:** rule names at their definition `class_` (8) with declaration (1).

**Replay:** go-to-definition on a rule use inside the grammar lands on its definition (injected reference); renaming `term` renames every use in the grammar and `calc::term` in user code.

**Large input:** 60 rules.

**Gaps:** one undefined rule removes the whole namespace and every later `calc::` use cascades (K11).

### Task 13: `args!`

**Interfaces:** `__macro args(std::meta::token_sequence ts)`, declaration position: `args!(ns { entry; ... });`. Entry: `[-x] [--long-name] [<NAME: type>] [= default] "help";` (no `<...>`: a `bool` switch) or a positional `<name: type> "help";`. Output in `namespace ns`: `struct options` (members named from the long flag or positional name, `-` -> `_`; switches `bool` default `false`; defaults from `= value`), `options parse(int argc, const char* const* argv)` as the design writes it (`cli::options o = cli::parse(argc, argv);`), building a Lyra parser (`lyra::cli`, `lyra::opt(o.member, "NAME")["-x"]["--long"]("help")`, `lyra::arg(o.member, "name")("help")`) and throwing `std::runtime_error(result.message())` when Lyra reports a failure, and `std::string help()` (the Lyra usage text). `args.h` does not include Lyra; the user includes `<lyra/lyra.hpp>` first. A single-word long flag's member is declared by the user's own token; a dashed one by `std::meta::id` (no position).

**Run cases** (`cxx26/examples/macros/test/args_test.cpp`, CTest, Lyra) with the design's `cli` block:
- `const char* a1[] = {"prog", "-v", "--count", "5", "in.txt"}; auto o = cli::parse(5, a1);`: `o.verbose == true`, `o.count == 5`, `o.dry_run == false`, `o.input == "in.txt"`
- `{"prog", "in.txt"}` gives `count == 3`; `{"prog", "--dry-run", "in.txt"}` gives `dry_run == true`; `{"prog", "-n", "7", "in.txt"}` gives `count == 7`
- `{"prog", "--bogus", "in.txt"}` throws `std::runtime_error`
- `cli::help()` contains `--verbose` and `Print more output`
- empty: `args!(none {});` declares `none::options` with no members and `none::parse` accepting only the program name

**Diagnostics** (clang lit with `-I %S/Inputs/lyra-stub`, a declarations-only stub: `lyra::cli`, `lyra::opt`, `lyra::arg`, `lyra::parse_result` enough for `-fsyntax-only`):

| Input | Message | At | Fix-it |
|---|---|---|---|
| `-v --verbose "a"; -v --version "b";` | `duplicate flag '-v'` + note `first used here` | second `v` / first `v` | - |
| `--count <N: int> "a"; --count <M: int> "b";` | `duplicate flag '--count'` + note | second / first | - |
| `-q "quiet";` | `flag '-q' needs a long name to name its member` | `q` | - |
| `--x <N: int>;` | `expected a help string` | `;` | insert ` ""` after `>` |
| `--n <N: nosuchtype> "a";` | C++ error `unknown type name 'nosuchtype'` | `nosuchtype` (injected) | - |
| `--n <N: int> = "x" "a";` | C++ error converting `"x"` to `int` (the default is injected C++) | `"x"` | - |

**Completion:** `<N: in|>`: C++ candidate `int` (type injected).

**Roles:** each flag, the `-`/`--` and the name together (two-token role), `field` (6); help strings none (K1).

**Replay:** go-to-definition on `o.count` in user code lands on `count` in `--count`; `o.dry_run` lands on the invocation (documented); the duplicate-flag note.

**Large input:** 50 flags (lit, with the stub).

**Gaps:** a duplicate flag removes `cli` and every use cascades (K11); dashed-flag members have no position (documented, no K item).

### Task 14: `tr!`

**Interfaces:** `template <const auto& Catalog> __macro tr(std::meta::token_sequence ts)`, invoked `tr!<messages>(key.path, name = expr, ...)`. Support: `struct i18n::entry { std::string_view key, text; };` and `using i18n::catalog = std::initializer_list<i18n::entry>;`, so a catalog is written as the design writes it, `inline constexpr i18n::catalog messages = { {"greeting.hello", "Hello, {name}!"}, ... };` (checked 2026-12-13: `tr!<messages>` binds `const auto&` to it and `Catalog.size()` works in the macro body). Message text uses `{name}` placeholders. Output: `std::format("<text with {N}>", args...)` with each argument evaluated once.

**Run cases** (`messages` = `{"greeting.hello", "Hello, {name}!"}`, `{"cart.items", "{count} items in your cart"}`, `{"cart.empty", "Your cart is empty"}`):
- `tr!<messages>(greeting.hello, name = std::string("Ann")) == "Hello, Ann!"`
- `tr!<messages>(cart.items, count = 3) == "3 items in your cart"`; `tr!<messages>(cart.empty) == "Your cart is empty"`
- empty: `tr!<messages>()` is the invocation error `tr! expects a message key`

**Diagnostics:**

| Input | Message | At | Fix-it |
|---|---|---|---|
| `greeting.helo` | `unknown message key 'greeting.helo'; did you mean 'greeting.hello'?` | key range | replace with `greeting.hello` |
| `greeting.hello` (no args) | `missing argument 'name' for 'greeting.hello'` | key range | insert `, name = ` after `hello` |
| `cart.empty, extra = 1` | warning `argument 'extra' is not used by 'cart.empty'` | `extra` | remove `, extra = 1` |
| `cart.items, count = 1, count = 2` | `argument 'count' given twice` + note `first given here` | second / first `count` | - |

**Completion:** `tr!<messages>(|)`: `greeting`, `cart` (value 7); `tr!<messages>(cart.|)`: `items`, `empty`, never `hello`; documentation of a final segment is the message text.

**Roles:** key segments `enum_constant` (11); argument names `parameter` (2).

**Replay:** segment completion after `cart.`; the missing-argument quick fix inserts `, name = `.

**Large input:** a catalog of 300 keys and 20 invocations.

**Gaps:** hover on a key cannot show the message text (K9).

---

### Task 15: PCH and module variants, and the cost measurement

**Files:**
- Test: `clang/test/Reflection/macro-examples/json-pch.cpp`, `clang/test/Reflection/macro-examples/sql-module.cppm`
- Create: `cxx26/dev/macro-examples/measure-clangd.sh`

**Interfaces:**
- Consumes: `json.h` (Task 6), `sql.h` (Task 10), `gen_large.py` subcommands (Tasks 4-14).
- Produces: `measure-clangd.sh <clangd> <example> <count>` prints `example count with_ms without_ms delta_ms`.

- [ ] **Step 1: Write the tests.** `json-pch.cpp`: a header part (behind `#ifndef MAIN`) that includes `json.h` and defines `inline auto config() { return json!({"port": 8080}); }`; RUN `-x c++-header -emit-pch -o %t.pch`, then the main part with `-include-pch %t.pch` invoking `json!({"a": 1, "a": 2})` with `-verify` (the duplicate-key error and note at the main file's tokens) and `static_assert`-free use of `config().port` under `-fsyntax-only`. `sql-module.cppm`: split-file; module `shopq` includes `sql.h` in the global module fragment and exports `std::vector<std::tuple<std::string, int>> adults(std::span<const shop::users>)` using `sql!`; the importer calls it; RUN `-std=c++29 --precompile` then compile the importer with `-fmodule-file=shopq=%t/shopq.pcm -fsyntax-only` - no diagnostics.
- [ ] **Step 2: Run them** - PASS (or file what fails as a gap and mark the test `XFAIL` with the issue number).
- [ ] **Step 3: Write `measure-clangd.sh`.** For one example: generate the large file, and a copy where each invocation is replaced by a string literal of the same length; time `clangd --check=<file>` three times each (median of wall time, `/usr/bin/time -f %e`); print the line.
- [ ] **Step 4: Measure** all eleven with their task's large-input count; post the table on the slice-0 issue; for any `delta_ms > 1000`, file a performance issue (design rule).
- [ ] **Step 5: Commit** `[examples] PCH and module variants, clangd cost measurement`.

### Task 16: Documentation, gate, gap issues

**Files:**
- Modify: `clang/docs/LanguageExtensions.rst` ("Macro diagnostics and editor roles (fork extension)": a short paragraph naming `cxx26/examples/macros` as the fork's example suite, not part of the library)
- Modify: `cxx26/examples/macros/README.md` (final table; known limits from the gap list)

- [ ] **Step 1: Docs** as above; the README lists for each example what it produces and its slice-0 limits. Commit `[docs] Example macros of the fork extension`.
- [ ] **Step 2: Gate.** In order, stop at the first failure: `nice ninja -C build-llvm -j6` (all tools); `cxx26/dev/testrun.sh check-clang`; `build-llvm/tools/clang/tools/extra/clangd/unittests/ClangdTests`; `build-llvm/bin/llvm-lit -sv clang-tools-extra/clangd/test`; `libcxx/utils/libcxx-lit build-libcxx -sv --param std=c++29 libcxx/test/std/experimental/token-injection`; the replay command (all scenarios, no FAIL); the examples build with `ctest`. Expected: no failures, or each failure proven to predate this slice against a clean checkout of the slice's base commit. The vocabulary audit does not apply: slice 0 adds no `__x` names and no library headers (`git diff --stat a33ae7cf9dc4 -- libcxx/include` is empty). ClangdTests per example start in slice 1: slice 0 changes no clangd code, so the replay scenarios carry the editor evidence; the 2026-10 stress harness was a session scratchpad and is gone, so the large-input replay of Task 15 stands in for it (plan call).
- [ ] **Step 3: Neovim check** (owner's stack, reference note `reference_nvim_blink_headless_harness`; drive input through `vim.defer_fn` chains): open `cxx26/examples/macros/demo/html.cpp` with the dev clangd, type `<d` inside the invocation and expect a blink item `div`; type `cou` inside a `format!` argument and expect `count`; read the semantic token at a tag (type `class`). Record the transcript on the slice-0 issue.
- [ ] **Step 4: Prune** `build-llvm/tools/clang/test/**/Output` and `build-libcxx/libcxx/test/**/Output` dirs of the runs.
- [ ] **Step 5: Gaps.** On the slice-0 issue, a summary comment: each gap with its example and the issue (K item's slice issue, or its own) that carries it.
- [ ] **Step 6: Advisor validation**, then close the slice-0 issue with the evidence (gate table, measurement table); push `cxx29` (`git -c credential.helper= ... push` per the reference note if the helper fails).

## Amendments during execution

- **Task 5a (`__role` in a preprocessor macro argument).** Found by `qty!`. `__role` on a token of an invocation inside a preprocessor macro argument (`ID(roled!(abc))`) failed the whole macro. It now records the role at the spelled token, and returns `false` when the token has no usable position. The `qty.h` workaround is removed.
- **Task 5b (completion before `)`, retracted).** The reported clangd bug did not exist. The `example-qty` replay steps were written with 1-based columns, but the harness takes a 1-based line and a 0-based column for request steps. So the "before `)`" step really completed after `)`. Task 5b fixed those steps and the replay README, and pins macro completion before `)` in `CodeCompleteTests.cpp`; no clangd or compiler code changed. A smaller real defect remains: completing *after* `name!(...)` offers namespace-scope items where `f(...)` offers none. It is filed as a gap.
