# Expression-macro examples

Eleven example macros (user code, P4380 `__macro` / `name!(...)`) and the
shared helper header `include/macro_kit.h`. C++29 only; the fork's clang and
libc++ are required.

## Building

    cmake -S cxx26/examples/macros -B build-examples -G Ninja \
          -DCMAKE_CXX_COMPILER=$HOME/.local/opt/clang-cxx29-local/bin/clang++
    nice ninja -C build-examples -j6
    ctest --test-dir build-examples

Lyra (command-line parsing) is fetched at a pinned commit; nothing third-party
is committed.

## Examples

| Macro | Modelled on | Produces | Demo command |
| --- | --- | --- | --- |
| `bitflags!` | Rust `bitflags!` | a flag-set struct with `\| & ^ ~`, `contains`, constants and a `std::formatter` (`bitflags.h`) | `demo_bitflags` |
| `qty!` | `mp-units` / `std::chrono` literals | a `units::quantity<units::dim<L,M,T>>` whose value is computed in SI by the macro, with unit hover and completion (`qty.h`) | `demo_qty` |
| `json!` | Rust `serde_json::json!` | a typed value from JSON-like tokens: a struct per object, `std::array`/`std::tuple` per array, C++ expressions as values, and `json_lib::dump` back to text by reflection (`json.h`) | `demo_json` |
| `html!` | Rust `maud!` / JSX | a `std::string` from HTML written as tokens: fixed markup escaped and folded while the macro runs, `{ expr }` holes escaped when they run, tag and attribute completion, located errors with fix-its (`html.h`) | `demo_html` |
| `format!` / `println!` | Rust `format!` / `println!` | one `std::format` / `std::println` call from a format string whose braces name variables, member paths, positional or named arguments, each evaluated once; unmatched braces and unused arguments are located errors with fix-its (`format.h`) | `demo_format` |
| `tex!` | LaTeX math / Julia `Symbolics` | a `double` expression from a TeX formula (`\frac`, `\sqrt`, `^`, subscripts, Greek letters, implicit multiplication): a sub-tree without variables is folded into one exact literal, a variable is the user's own token, with command completion and located errors with fix-its (`tex.h`) | `demo_tex` |
| `sql!` | Rust `sqlx::query!` / C# LINQ | a typed query from a SELECT written as tokens, checked against the structs of a namespace: `row` is the tuple of the selected member types, `run` filters and sorts a span of rows, `to_string` prints the SQL; `{expr}` parameters, completion of columns, tables and keywords, hover and rename through each column token, located errors with fix-its (`sql.h`) | `demo_sql` |
| `regex!` | CTRE / Rust `lazy-regex` | a matcher written as C++ for a pattern string (ECMAScript subset with named groups and `\k<name>`): `match` and `search` return an optional struct made for the invocation, with `whole` and a `std::string_view` per named group; backtracking, constant-evaluable, nothing of the pattern read at run time; located errors with a fix-it for a misspelt group name (`regex.h`) | `demo_regex` |
| `grammar!` | PEG.js / Rust `pest` / Boost.Spirit | a parser written as C++ for a PEG (`/` choice, `* + ?`, `"literals"`, `['a'-'z']` classes, rule references): a struct per rule (`value` follows the expression: tuple, variant, vector, optional, `std::unique_ptr` for a cycle; `text` is what it matched) and a `parse_<rule>` function, the rule names the user's own tokens; located errors for an undefined rule (with a fix-it), a duplicate, a missing `=` and left recursion, a warning for an unused rule, completion of rule names (`grammar.h`) | `demo_grammar` |
| `args!` | Rust `clap` derive / Lyra | a command line written as tokens (`-v --verbose "help"; -n --count <N: int> = 3 "help"; <input: std::string> "help"`): an `options` struct (members from the long flags, `-` as `_`, the types and defaults the user's own C++), `parse(argc, argv)` over a Lyra parser that throws `std::runtime_error` with Lyra's message, and `help()`; located errors for a duplicate flag, a flag with no long name, a missing help string (with a fix-it) and a malformed entry, completion of the type (`args.h`; links Lyra, run cases in `args_test`) | `demo_args` |
| `tr!` | Rust `fluent` / `gettext` macros | a message looked up by its key in a catalog while the program compiles, `tr!<messages>(cart.items, count = 3)` becomes one `std::format` call with the `{name}` placeholders numbered and each argument evaluated once; an unknown key (with a did-you-mean fix-it), a missing argument (with a fix-it), a duplicate argument and a malformed placeholder are located errors, an unused argument a warning with a fix-it; completion of key segments with the message text as documentation (`tr.h`) | `demo_tr` |
| (the rest are added as each example lands) | | | |

`demo/hello_kit.cpp` is the smoke test of `macro_kit`.
