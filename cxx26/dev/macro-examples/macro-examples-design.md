# Expression-macro example suite and the remaining macro API (design)

Status: approved by the owner 2026-12-13. Date: 2026-12-13. Follows epic #533
(closed 2026-11-18) and the two drafts in `cxx26/papers/`.

## Intent and why

Epic #533 gave expression macros (P4380R1, `-std=c++29`) a fork extension API in
`<__meta/token_locations.h>` (`std::meta::__x`): token locations, located
errors/warnings/notes with fix-its, token roles for highlighting, and
macro-supplied completion. The goal set then was the rust-analyzer experience
for proc-macro DSLs. Nothing real has been built on the API: the only `html!`
code is test fixtures that return `^^{ }`.

A good API is proven by several real users. P4380R1 itself carries about ten
worked examples. This work builds a suite of eleven example macros (some modelled
on well-known Rust macros, some made up to exercise a specific part of the
API), lets the gaps they hit decide what the API still needs, and rewrites the
papers around them. The examples are the proof that the editor experience
works, the regression tests that keep it working, and the papers' evidence.

## Owner decisions (2026-12-13)

- Real examples drive the work; API gaps they expose get fixed; the papers are
  rewritten around them. Not only `html!`: a suite of about ten macros, partly
  from Rust, partly made up to demonstrate the API. The owner added a math /
  LaTeX example (`tex!`).
- In `html!`, text content is written as string literals (as Rust's yew does),
  because the raw argument is lexed as C++: `Tom's` opens a character literal
  and `//` starts a comment, which breaks the invocation. No lexer change.
- `html!` evaluates to a `std::string` built at run time: fixed markup joined at
  compile time, `{ expr }` holes formatted and HTML-escaped at run time.
- Not every example evaluates to a string. A macro transforms a token sequence
  into any token sequence, and the suite must show it: nested data structures
  (a small ADT for `sql!`, typed nested records for `json!`), generated types
  (recursive ones for `grammar!`), declarations, and generated code.
- The format example mirrors Rust: `format!` and `println!` (not `fmt!`).
- Examples are user code: they live in the global namespace (their support
  types in their own namespaces such as `sql_lib::`, `json_lib::`, `units::`) and
  showcase the standard library and fork API. They never live in `std` and
  never become part of the standard library.
- A support namespace cannot share its name with the macro (a global macro
  `json` and a global `namespace json` are a redefinition, checked
  2026-12-13), so support namespaces carry a `_lib` suffix: `html_lib::`,
  `json_lib::`, `sql_lib::`, `regex_lib::`.
- `tex!` is a small subset that computes primitive operations, not a math
  engine: a constant formula evaluates to its value at compile time. Examples may target an existing library from the code they generate,
  as P3394R0/R1's command-line example did with Lyra (`args!` does this).
- Approach A (below): build the examples on today's API first, then one slice
  per gap, each ending in a visible editor result; papers last.
- Second round (2026-12-13), all as recommended:
  - A macro that reported errors may supply a recovery expansion (K11).
  - `name!(...)` and `name(...)` look only at macros and only at functions
    respectively (G1 resolution, a documented fork deviation).
  - Third-party libraries (Lyra for `args!`) come from a separate examples
    build that fetches them at a pinned version; nothing third-party is
    committed to the fork tree.
  - HTML tag names are highlighted with the standard `class` kind.

## Goals

1. Eleven example macros (below), each with run-time behaviour tests, diagnostics
   tests and editor tests, compiled against the fork. Between them they produce
   every kind of result in "What the examples produce", and each result is
   checked by tests on its type and value, not only on its text.
2. In the owner's editor (Neovim + blink, through clangd) the examples show
   what their table row promises: highlighting, completion, hover,
   go-to-definition, located errors with fix-its, and highlighting that stays
   while the input is broken (as long as the invocation still lexes).
3. Every API addition is needed by at least one example, is tested, documented
   in `clang/docs/LanguageExtensions.rst`, and appears in a paper.
4. The papers use the examples (compiled against the fork) and refreshed
   implementation-experience numbers.

## Non-goals

- New lexing modes (verbatim HTML, raw text). Input that does not lex as C++
  tokens is not supported by any example.
- Libraries: each example is the smallest implementation that shows its
  editor features (no components or DOM for `html!`, no database for `sql!`, a
  minimal matcher for `regex!`).
- Shipping any example or support code in libc++ (it would fail the
  non-standard-vocabulary release gate). They live in the fork's tests.
- Cross-file find-references or rename for DSL tokens through the index.
- LSP linked editing (`textDocument/linkedEditingRange`, typing over a start
  tag edits the end tag): clangd has no handler and the owner's Neovim does not
  enable it. K4 gives go-to-definition, highlight and rename of the pair.
- Lifting the limits that stay by design: no roles after a fatal error, none
  for tokens stored in a PCH or module, no completion in dependent invocations.
- Publishing or submitting the papers.

## Documented limit (not a goal to remove)

While an invocation has a macro-reported error, the expansion fails, so the C++
inside it (holes, injected expressions) is not parsed: no C++ hover, rename or
highlighting there until the error is fixed. Slice 1 keeps the macro's own
records (roles, references) alive in that state; the C++ parts come back when
the input is valid again, except for the C++ a macro puts in its recovery
expansion (K11), which keeps working: every example that has holes or declares
names supplies one. Completion is different, see "Completion while typing".

## Anti-goals (failure even if it "works")

- Wrong editor information. When expansions disagree, show nothing (the
  existing rule for roles and quote tokens), never a guess.
- Any effect on translation: the editor records must not change what a program
  means, and existing macros must behave exactly as before.
- Renumbering existing role or completion enum values (private transport ABI)
  or changing the indices of clangd's existing semantic-token legend entries.
- Noticeable editor lag or step-limit failures for large realistic inputs.
- Tests that pass vacuously (a `never-contain` without a matching
  `must-contain`; a refusal test flipped to success).

## Constraints

- C++29 only. New names are reserved (`std::meta::__x::__name`), declared only
  in `<__meta/token_locations.h>`, not exported by `<meta>` or `import std;`,
  and documented as a deviation. Earlier modes declare nothing.
- P4380R1 has no normative wording; P2758R5 `constexpr_error_str` semantics are
  not changed.
- Transport to clangd stays private remarks that clangd intercepts and hides
  (the `-Rmacro-role` pattern); enum values are explicit.
- Builds run `nice -j6`; /home has about 24 GB free; prune lit `Output/` after
  gates. Work is tracked in GitHub issues on `spwn02/clang-cxx26` (always
  `-R`), milestone "C++29: Token Sequence Injection (P4380)"; no private
  project names in issue text; an issue closes only with advisor validation.

## Approaches

| | Approach | Trade-off |
|---|---|---|
| **A (chosen)** | Build the examples on today's API, then one slice per gap, each ending in a visible editor result; papers last. | Every addition has a real need behind it and the editor improves early; names may change once or twice. |
| B | Design a complete "API v2" up front, implement it, then build the examples. | More coherent API and one paper revision, but designs features before a need is shown, and the editor shows nothing new for a long time. |
| C | No new API: examples rely on anchor references (injecting C++ names built from user tokens); only clangd is fixed. | Smallest change, but cannot cover names that are C++ keywords (`class`, `for`) or span tokens (`data-id`), cannot point inside string literals, and shows nothing while the input is broken. |

## Completion while typing (recommended practice; no Sema change)

In a completion parse the macro sees the whole invocation: the completion
token stands for the identifier being typed, and the tokens after the cursor
are still there (the lexer continues past the completion point;
`ParseMacroRawArgument` collects up to the closing bracket; existing tests get
candidates with `>)` after the cursor). Brackets `()[]{}` must balance for the
invocation to parse at all. What is usually unfinished while typing is the DSL
itself (`<div cla` before `>` is typed). A probe (2026-12-13) showed that a
macro which calls `__error` gets no completion candidates delivered, and a
failed expansion's holes are never parsed, so C++ completion inside them is
empty too.

Rule for every example: when any input token satisfies `__is_completion`, the
macro reports no errors, treats unfinished DSL constructs as closed, and
injects the piece of C++ (hole, expression, type) that contains the completion
token, so C++ completion reaches its real context through the existing
injected-token path. The macro may use input after the cursor to narrow its
candidates (`sql!` offers the columns of the table named in the `FROM` clause
that follows the `SELECT` list).
This is documented as the recommended practice for macro authors and stated in
the editor paper. Slice 1's "deliver records on macro-reported failure" applies
to roles and references only, not to completion candidates: with the rule above
a completing expansion does not fail.

## The example suite

| # | Macro | Modelled on | Produces | What it shows that the others do not |
|---|---|---|---|---|
| 1 | `html!` | yew `html!` | a `std::string` (fixed parts folded at compile time) | markup DSL with C++ holes; paired start/end tags; highlighting while broken |
| 2 | `format!`, `println!` | Rust `format!` / `println!` (inline captures, named arguments); C++ string-interpolation proposals | a rewritten call: `std::format` / `std::println` with the captures moved out of the string into arguments | errors and roles at positions inside a string literal; C++ names captured from inside a string are real references (hover, go-to-definition, rename edits the string) |
| 3 | `sql!` | sqlx `query!` (schema from a reflected C++ struct instead of a database) | a small typed ADT: the query as a tree of `sql_lib::` node objects whose types record the columns (as member pointers), the predicate and the row type | DSL tokens that mean C++ declarations (hover shows the member, go-to-definition, renaming the member edits the query); completion from reflection; notes at C++ declarations; DSL-local names (table aliases) |
| 4 | `regex!` | `lazy_regex::regex!`, CTRE | generated code: a matcher compiled to straight-line C++ for this pattern, plus a result struct with one member per named group | errors at one character of a pattern; group names that become C++ members declared inside the string |
| 5 | `json!` | serde_json `json!` | a typed nested record: one generated struct per object, `std::array`/`std::tuple` for arrays, member names from the keys | several errors in one invocation, notes, insert/remove fix-its; member declarations located inside string keys |
| 6 | `bitflags!` | bitflags | declarations: a type with constants, operators and a formatter | a declaration macro built on today's API only: the baseline of what needs no new API, and semantic checks done by injecting C++ at the user's tokens |
| 7 | `grammar!` | rust-peg `parser!`, pest | generated recursive types and functions: one parse-tree type per rule (mutually recursive, forward-declared) and one parse function per rule | rules navigable and renameable through injection; diagnostics with a chain of notes (left-recursion cycle) |
| 8 | `qty!` | made up (units of measure, uom-like) | a value whose type is computed at compile time (`quantity<length^1 time^-2>`) | range diagnostics over a sub-expression with notes on each operand; unit names that mean C++ entities; completion after a number |
| 9 | `args!` | clap's `arg!`; P3394's Lyra-based command-line example | declarations: an options struct and a parser built from Lyra calls (a third-party library as the target of generated code) | names built from touching tokens (`--dry-run`); struct members declared by the user's flag tokens; compile-time checks of what Lyra checks at run time |
| 10 | `tr!` | made up (message catalogue) | a `std::string` (the formatted message) | hover text supplied by the macro from a data table (keys are not declarations); segment-wise completion of dotted keys; a fix-it that inserts a missing argument |
| 11 | `tex!` | made up (a small subset of LaTeX math) | a value computed by the macro at compile time when the formula is constant; otherwise inline arithmetic with the constant parts folded | parsing with precedence and implicit multiplication; positions inside a non-string token (`4ac` is one token); a computed hover (the formula in Unicode, its value); snippet completion (`\frac` inserts both brace groups) |

### What the examples produce

The point of an expression macro is to turn one token sequence into another,
and the suite covers the kinds of result that matter:

| Result | Examples |
|---|---|
| A plain value (string) | `html!`, `tr!` |
| A rewritten call | `format!`, `println!` |
| A nested data structure of library node types (an ADT) | `sql!` |
| New types made for this invocation, nested | `json!`, `regex!` (result struct) |
| Mutually recursive generated types | `grammar!` |
| Declarations at namespace scope | `bitflags!`, `args!`, `grammar!` |
| Generated code (control flow, loops) | `regex!`, `grammar!`, `tex!` (arithmetic) |
| A type computed at compile time | `qty!`, `sql!` (row type) |
| A value computed at compile time by the macro body | `tex!` (constant formulas), `qty!` (unit scaling) |
| Calls into a third-party library | `args!` (Lyra) |

Tests check the result itself (`static_assert` on types, run-time values,
`-ast-print` of the expansion for one case per row), not only that it compiles.
Hover on a variable initialized from a macro shows the produced type, which is
how a user sees the structure in the editor.

### 1. html!

```cpp
std::string page = html!(
  <ul class="items" data-count={ items.size() }>
    <li>"Tom's page"</li>
    <li class="active">{ user.name }</li>
    <br/>
  </ul>
);
```

- Element `<name attrs...> children </name>`; void elements (`br`, `img`,
  `input`, `meta`, `link`, `hr`, ...) take no children and no end tag; `<x/>`
  is accepted for void elements.
- Names are an identifier or keyword token joined with `-` and following
  identifiers when the tokens touch. Two tokens touch when both have a source
  location, they are in the same file, and the first one's `__token_end`
  equals the second one's `__token_begin`. A token without a location never
  touches anything.
- Attribute: `name`, `name = "string"`, or `name = { expr }`. Children: string
  literals (text), `{ expr }` holes, elements. Whitespace outside string
  literals is not output. Text is literal and always escaped (`"&amp;"` prints
  `&amp;amp;`).
- Value: a prvalue `std::string`. Fixed markup between holes is escaped and
  joined at compile time; each hole appends `std::format("{}", expr)` escaped
  for its context (text or attribute value). The hole's tokens are injected
  unchanged. A do expression (P2806) is the natural expansion shape.
- Errors, all in one evaluation:

  | Problem | Diagnostic | Fix-it |
  |---|---|---|
  | Unknown tag (no `-`, not in the table) | error on the name | closest known tag, if close |
  | Unknown attribute for the tag (not global, not `data-*`/`aria-*`) | warning on the name | closest known attribute |
  | End tag does not match | error on the end tag's name, note at the start tag | expected name |
  | Element not closed | error on the start tag | insert `</name>` after the last token |
  | End tag with nothing open | error | remove the end tag |
  | Void element with children or an end tag | error | remove the end tag |
  | Attribute value not a string or `{ }` | error | wrap in quotes |
  | Duplicate attribute | error, note at the first | remove the duplicate |
  | Bare text between tags | error "text must be a string literal" | wrap the touching tokens in quotes |

- Editor: punctuation, tags (the standard `class` kind, owner's choice) and
  attributes (`field`, which clangd sends as LSP `property`) highlighted; tag and attribute
  completion (the open element's name first after `</`); hover and
  go-to-definition on tags and attributes (documented entities in an `html_lib::`
  support namespace); go-to-definition and document highlight between a start
  and end tag; C++ features inside holes.

### 2. format! and println!

```cpp
std::string s = format!("Hello {name}, you owe {total:.2f} ({count} items)");
// expands to std::format("Hello {}, you owe {:.2f} ({} items)", name, total, count)
println!("{name} has {n} new {kind}", kind = msgs.kind());
// expands to std::println("{} has {} new {}", name, n, msgs.kind())
println!("{0} + {0} = {1}", x, 2 * x);   // positional, as in Rust
```

- Mirrors Rust's `format!` and `println!`: inline captures (`{name}`, and `a.b`
  member paths as an extension), named arguments (`kind = expr`, which win
  over a capture of the same name), positional `{}` and `{0}` with extra
  arguments. Both macros share one parser; `print!` and `eprintln!` would be a
  few lines more and are not required.
- Format specs are `std::format`'s, not Rust's (`{total:.2f}`; Rust's `{:?}`
  passes through as C++'s `?` debug spec, valid for strings and characters).
  Type errors in a spec are `std::format`'s compile-time errors.
- Errors at the exact character: an unmatched `{` or `}` (fix-it doubles it),
  an empty or malformed capture, a named argument that is never used (warning,
  fix-it removes it), a positional index out of range. An undeclared captured
  name is an ordinary C++ error reported at its position inside the string,
  because the injected identifier carries that position.
- Editor: `{`/`}` and format specs highlighted; captured names highlighted as
  the variables they are, with hover, go-to-definition, and rename of the
  variable editing the string; a named argument goes to its use inside the
  string (K4); completion of names in scope inside `{na|}` (slice 5).
- Names: the macros are declared in the global namespace as `format` and
  `println`, like every example. They are user code that calls
  `std::format`/`std::println`, not part of `std`. They collide with those
  functions only when user code also writes `using namespace std;` (gap G1
  below).
- On today's API they work with errors on the whole string token and no
  navigation: the "before" picture for slice 4.

### 3. sql!

```cpp
namespace shop {
  struct users  { std::string name; int age; std::string email; };
  struct orders { int id; std::string user; double total; };
}
auto q = sql!<^^shop>(SELECT u.name, u.age FROM users AS u
                      WHERE u.age > {min_age} AND u.name <> "root");
for (auto [name, age] : q.run(rows)) { ... }   // rows: std::span<const shop::users>

// q has this shape (types abbreviated):
// sql_lib::select{
//   sql_lib::columns<&shop::users::name, &shop::users::age>{},
//   sql_lib::from<shop::users>{},
//   sql_lib::where{ sql_lib::and_{ sql_lib::gt{ sql_lib::col<&shop::users::age>{}, sql_lib::param{min_age} },
//                          sql_lib::ne{ sql_lib::col<&shop::users::name>{}, sql_lib::lit{"root"} } } } }
```

- Tables are found among the members of the schema namespace, columns among
  the non-static data members of the table, both by reflection. The schema
  reaches the macro as an explicit template argument, `name!<Args>(...)`
  (checked 2026-12-13: `template <std::meta::info S> __macro sql(token_sequence)`
  invoked as `sql!<^^shop::users>(...)` compiles; `sql<...>!(...)` does not).
- The result is a small ADT: a tree of `sql_lib::` node objects (select, columns,
  from, where, and/or/not, comparisons, column, parameter, literal). Columns
  are member pointers spliced from reflections, parameters hold the hole's
  value, and `decltype(q)::row` is `std::tuple` of the selected members' types.
  The library interprets the tree: `run` filters an in-memory span (no
  database) and `to_string` prints SQL. Tests check the tree's type and the
  rows returned.
- Errors: unknown table or column with "did you mean" from reflection and a
  fix-it; ambiguous column with a note at each candidate member's C++
  declaration; alias used but not declared.
- Editor: keywords highlighted; table and column tokens mean the C++ type and
  member (hover shows the member's type and comment, go-to-definition opens it,
  renaming the member edits the query, the token is highlighted as a field);
  `u` in `u.name` goes to `users AS u` (DSL-local name); completion of tables
  after `FROM`, of columns after `SELECT`/`WHERE`/`u.`, of keywords; C++ inside
  `{ }` holes.

### 4. regex!

```cpp
auto date = regex!(R"((?<year>\d{4})-(?<month>\d{2})-(?<day>\d{2}))");
if (auto m = date.match(text)) use(m->year, m->month, m->day);
```

- Validated at compile time and compiled to code: the macro emits a matcher
  for this pattern as straight-line C++ (nested loops and tests, backtracking
  where the pattern needs it), not a pattern string interpreted at run time.
  The match result is a struct with one `std::string_view` member per named
  group. Tests compare the matcher with a reference engine on a fixed corpus.
- Errors at the exact character: unbalanced parenthesis (note at the opening
  one), bad escape, quantifier with nothing to repeat, duplicate group name
  (note at the first).
- Editor: the pattern highlighted as `regexp`, group names and escapes marked;
  the members' declarations are the group names inside the string, so
  go-to-definition on `m->year` opens the pattern at `year`, and renaming the
  member edits the pattern. A backreference `\k<year>` goes to its group.

### 5. json!

```cpp
auto cfg = json!({
  "port": 8080,
  "hosts": ["alpha", "beta"],
  "tls": { "enabled": true, "cert": cert_path },
  "content-type": "text/html",
});
int  p  = cfg.port;                 // members generated from the keys
bool on = cfg.tls.enabled;          // nested record
std::string text = json_lib::dump(cfg); // serialized by reflection over the members

auto bad = json!({ "a": 1, "a": 2, });  // error: duplicate key, note at the first;
                                         // warning: trailing comma, fix-it removes it
```

- Values are literals, nested objects/arrays, or any C++ expression up to the
  next `,` at the same depth (injected unchanged; its type is the member's
  type). Each object becomes a struct generated for this invocation with one
  member per key; an array becomes `std::array` when its elements have one
  type and `std::tuple` otherwise. Keys become member names with `-` and spaces
  turned into `_` (`content_type`). Checked 2026-12-13: a macro can expand to a
  do expression that declares a local struct (with a nested anonymous struct
  member) whose member names come from its tokens and returns an instance;
  `c.tls.enabled` compiles and `nonstatic_data_members_of` sees the members, so
  `json_lib::dump` by reflection works.
- Errors: duplicate key (error, note), trailing comma (warning, remove), missing
  `:` (error, insert), key not a string literal (error, wrap in quotes), a key
  that is no valid member name even after the mapping, or two keys that map to
  the same name (error, note at the other key).
- Editor: keys as properties, `true`/`false`/`null` as keywords, numbers as
  numbers; C++ features in value expressions. The member declarations are the
  keys inside their string literals (K5/K6), so completion after `cfg.` lists
  the keys, go-to-definition on `cfg.port` opens `"port"`, and renaming the
  member edits the key.

### 6. bitflags!

```cpp
bitflags!(permissions : std::uint8_t {
  read  = 1 << 0,
  write = 1 << 1,
  exec  = 1 << 2,
  all   = read | write | exec,
});
permissions p = permissions::read | permissions::write;
```

- Declares a struct with `static constexpr` flags, the bit operators,
  `contains`, and a `std::formatter`.
- Checks are injected C++ placed on the user's tokens: a value that does not
  fit the underlying type, or overlapping single-bit flags, fails a
  `static_assert` whose location is the value tokens.
- Editor: flag names are declarations (today's API already makes them
  navigable and renameable); roles add `enumMember` + `declaration|readonly`.
  The point of this example is to show what works with no new API.

### 7. grammar!

```cpp
grammar!(calc {
  expr   = term (("+" / "-") term)*;
  term   = factor (("*" / "/") factor)*;
  factor = number / "(" expr ")";
  number = ['0'-'9']+;
});
std::optional<calc::expr> tree = calc::parse_expr("1+2*3");
```

- Each rule becomes a generated type named by the rule token: a sequence is a
  struct of its parts, an alternative a `std::variant`, a repetition a
  `std::vector`, a literal or character class a `std::string_view`. The types
  are mutually recursive (`factor` contains an `expr`), so the macro emits
  forward declarations and indirection (`std::unique_ptr`) where a rule
  reaches itself. Each rule also gets a `parse_<rule>` function, and each use
  of a rule inside another is a reference to its type, so go-to-definition,
  references and rename work through injection. Tests walk the tree of a
  parsed input and compare it with the expected structure.
- Errors: undefined rule ("did you mean", fix-it), duplicate rule (note at the
  first), left recursion (error at the recursive use, one note per rule along
  the cycle), unused rule (warning).
- Editor: literals and character classes highlighted; completion of rule
  names.

### 8. qty!

```cpp
auto g = qty!(9.81 m/s^2);
auto d = qty!(3 km + 200 m);      // 3200 m
auto e = qty!(3 km + 2 s);        // error at '+': cannot add length and time,
                                  // notes on '3 km' (length) and '2 s' (time)
```

- Units come from a table of documented `constexpr` unit objects in a `units::`
  namespace. The macro computes the dimension at compile time and produces a
  value of type `units::quantity<units::dim<L, M, T, ...>>`, with the number
  scaled to SI (`3 km + 200 m` is `quantity<dim<1,0,0>>{3200.0}`). Dimensions
  are checked by the macro; tests `static_assert` the produced types.
- Errors: unknown unit ("did you mean", fix-it), dimension mismatch (error on
  the operator, a range note on each operand), exponent not an integer.
- Editor: units mean their C++ unit objects (hover shows "kilometre = 1000 m",
  go-to-definition), numbers highlighted, completion of unit names after a
  number. Unit hover stays while another unit in the same invocation is wrong.

### 9. args!

```cpp
args!(cli {
  -v --verbose             "Print more output";
  -n --count <N: int> = 3  "How many times";
  --dry-run                "Do nothing";
  <input: std::string>     "Input file";
});
cli::options o = cli::parse(argc, argv);   // o.verbose, o.count, o.dry_run, o.input
```

- Declares an options struct whose members are named from the long flags
  (`dry-run` becomes `dry_run`), and a `parse` function whose body builds a
  Lyra parser (`lyra::cli() | lyra::opt(o.verbose)["-v"]["--verbose"]("Print
  more output") | ...`), the same library P3394R0/R1 used for their
  annotation-based command-line example. The macro checks what Lyra would only
  report at run time (duplicate flags, a flag with no name) at compile time, at
  the user's tokens. Types are injected C++, so they get C++ completion and
  errors.
- Lyra (header-only, Boost Software License) is a dependency of this example
  only. A separate examples build (CMake, using the fork toolchain) fetches it
  at a pinned version; nothing third-party is committed to the fork tree. The
  `args!` run tests live in that build; its compile-time diagnostics tests do
  not need Lyra and can live with the others.
- Errors: duplicate short or long flag (note at the first), flag with no long
  name and no positional name, default value checked by injected C++.
- Editor: flags highlighted. A single-word long flag names its member with the
  user's own token, so go-to-definition on `o.count` opens `count` in
  `--count`, and renaming the member edits the flag (today's API). A dashed
  flag (`--dry-run`) produces a member spelled differently (`dry_run`) that has
  no source position: go-to-definition lands on the invocation and rename is
  refused (my call; no API is added for renamed spellings).

### 10. tr!

```cpp
inline constexpr i18n::catalog messages = {
  {"greeting.hello", "Hello, {name}!"},
  {"cart.items",     "{count} items in your cart"},
};
std::string s = tr!<messages>(greeting.hello, name = user.name);
```

- Keys are dotted token paths; arguments are `name = expr` (expressions
  injected). The value is the formatted message.
- Errors: unknown key ("did you mean", fix-it), missing argument (error on the
  key, fix-it inserts `, name = `), extra argument (warning, remove).
- Editor: hover on a key shows its message text (keys are data, not
  declarations); completion one segment at a time (`greeting.` offers
  `hello`).

### 11. tex!

```cpp
constexpr double phi = tex!(\frac{1 + \sqrt{5}}{2});      // expands to the literal 1.6180339...
constexpr double v   = tex!(\frac{4}{3} \pi \cdot 2^3);   // expands to the literal 33.5103...
double x1   = tex!(\frac{-b + \sqrt{b^2 - 4ac}}{2a});      // a, b, c are C++ variables
double area = tex!(\frac{\pi}{4} d^2);                     // 0.7853981633974483 * d * d
```

- A small subset, not a math engine (owner, 2026-12-13): numbers, single-letter
  variables with subscripts (`x_i` is `x[i]`) and Greek-letter variables
  (`\alpha` is the C++ variable `alpha`), `+`, `-`, `\cdot`, `\times`, `/`,
  `\frac`, `^` with an integer exponent, `\sqrt`, parentheses
  (`\left( \right)` too), the constant `\pi`, and implicit multiplication of
  adjacent factors (`4ac` is `4*a*c`).
- The macro parses the formula into a tree, evaluates every constant sub-tree
  in its own body and emits the result as a numeric literal (checked
  2026-12-13: `std::sqrt` is usable in a macro body and `\(v)` turns a computed
  `double` into a literal token). A formula with no variables becomes one
  number; otherwise the variable parts become inline C++ arithmetic around the
  folded constants. Variables are injected as C++ names, so their C++ meaning,
  errors and editor features come from C++.
- Lexing (checked 2026-12-13): `\frac` arrives as `\` + `frac`; `2a`, `4ac` and
  `3.5y_1` arrive as one numeric token each and are split by the macro;
  commands starting with `\u`, `\U` or `\N` draw a `-Wunicode` warning at the
  user's source (none is in the subset; recorded as a limit for other DSLs).
- No existing C++ library parses LaTeX math (searched 2026-12-13; ExprTk,
  TinyExpr++ and MEL take plain-text syntax at run time), and none could run in
  a macro body. Parsing and computing at compile time is the point of the
  example.
- Errors: unknown command ("did you mean", fix-it `\farc` to `\frac`), wrong
  number of brace arguments (`\frac{a}`: error on `\frac`, fix-it inserts
  `{}`), unbalanced braces (note at the opening one), a missing operand (error
  at the operator), a non-integer exponent, a constant zero denominator or a
  constant negative radicand (error on that sub-expression's range). An
  undeclared variable is a C++ error at the letter itself, also inside `4ac`
  (needs K6).
- Editor: commands (the `\` and the name together) highlighted, numbers as
  numbers, variables as the C++ variables they are; hover on a command shows
  its documentation; hover anywhere in the invocation also shows the formula
  rendered in Unicode (`(−b + √(b² − 4ac)) / 2a`) and, for a constant formula
  or sub-formula, its computed value; completion after `\` offers the commands
  with documentation, `\frac` inserting `frac{|}{}` with tab stops (K10).

## Gaps found while designing (probes of 2026-12-13)

- **G1 - a macro and a function with the same name.** Name lookup for
  `name!(...)` must find only expression macros (`Sema::GetMacroParameterShape`,
  `SemaExpr.cpp`), and a call `name(...)` that finds a macro is refused. With a
  global `format`/`println` macro and `using namespace std;`, both
  `format!("{}", n)` ("'format' is not an expression macro") and the ordinary
  call `format("{}", n)` ("is an expression macro and must be invoked as
  format!(...)") fail. It is not only the using-directive: with nothing but
  the global macro in scope, a plain `format("{}", s)` with a `std::string`
  argument (meant for `std::format`, found by argument-dependent lookup) is
  refused the same way; `format!(...)` itself works there. Rust avoids this
  because macros have their own namespace. Resolution (owner, 2026-12-13): a
  lookup for `name!(...)` keeps only the expression macros it found and a call
  `name(...)` keeps only the non-macros, including functions found by
  argument-dependent lookup; an error remains when the kept set is empty. Fixed in slice 0 because `format!`/`println!` need it; a documented
  fork deviation (P4380R1 gives no lookup rule; the ported prototype refuses
  mixed results), tested with `using namespace std;`, and raised in the editor
  paper or with the P4380 authors. Tests cover the using-directive case and
  the argument-dependent-lookup case.
- **G2 - `-Wunicode` on `\u`, `\U`, `\N` in raw arguments.** The lexer treats
  them as universal-character-name attempts and warns at the user's source,
  though the tokens arrive intact. No example needs such a command; recorded as
  a documented limit unless a later DSL needs it.
- **G3 - completion dropped when the macro reports an error.** Handled by the
  "Completion while typing" practice above; no Sema change.
- **G4 - range diagnostics are not ranges (existing bug).** The two-token forms
  of `__error`, `__warning` and `__note` read the last token but report only at
  the first (`macro_located_diagnostic` in `ExprConstantMeta.cpp` never uses
  it), so no range is underlined. Fixed first in slice 0 (`qty!`, `tex!` and
  `html!` depend on it); check the two-token `__role` and the fix-it ranges the
  same way.

## API additions (each needed by named examples)

| | Addition | Needed by | Slice |
|---|---|---|---|
| K1 | More role kinds: the LSP standard token types clangd's legend lacks: `string`, `keyword`, `number`, `regexp`, `decorator`, `event` (not `property` or `comment`: `field` already maps to LSP `property`, inactive code to `comment`) | 1, 2, 3, 4, 5, 7, 8 | 1 |
| K2 | Records from a macro-reported failure: when an expansion fails only because the macro reported located errors, Sema still delivers its roles and references (today they are dropped in the located-error branch of `SemaExpr.cpp`). Evaluation failures deliver none; completion candidates are not affected (see "Completion while typing") | all | 1 |
| K3 | `__refers_to(token[, token], info, bool rename_through = false)`: the token (or range) means the entity the reflection designates. clangd treats it as a reference for hover, go-to-definition, in-file references and document highlight, and highlights it by the entity's kind unless a role is given. Renaming the entity edits the token only when `rename_through` is set and the token's spelling equals the entity's name (`sql!` columns set it; `html!` tags and `qty!` units do not, so renaming a support entity never rewrites markup). A rename started on a token without `rename_through` is refused with a reason | 1, 3, 8 | 2 |
| K4 | `__link(token use, token def)`: a DSL-local definition and its uses inside one invocation: go-to-definition, document highlight, in-invocation rename. When the definition token is also the declaration of a C++ entity (a `regex!` group member made by K6), renaming that entity also edits the linked uses (`\k<year>`). LSP linked editing is not included (see non-goals) | 1, 3, 4 | 3 |
| K5 | Positions inside a token: `__slice(token, begin, end)` returns a token that stands for part of a token's spelling: a string literal's contents, or a piece of a numeric or identifier token such as `a` in `4ac` (offsets count source characters of the spelling, quotes and prefix included). It is accepted wherever a token is accepted by diagnostics, fix-its, roles, K3 and K4 | 2, 4, 11 | 4 |
| K6 | Located identifiers: an identifier token made from a slice (`__id(slice)`) keeps the slice's position, so an injected C++ name that came from inside another token is a reference at that position (hover, go-to-definition, rename editing the string, errors pointing there) | 2, 4, 11 | 4 |
| K7 | Completion inside a string literal of the raw argument: the completion token is delivered inside the string (with its offset), so `format!("{na|}")` can complete names in scope. Investigate first; if the lexer cannot do it safely, it becomes a documented limit | 2, (4) | 5 |
| K8 | Notes at a declaration: `__note(info, message)` puts a note at the declaration the reflection designates ("column 'age' declared here") | 3, (8) | 2 |
| K9 | Macro-supplied hover text: `__hover(token[, token], text)` for tokens that mean data rather than a declaration, or for computed information about a range. When several records cover a token (a command, and the whole formula), all are shown, innermost first. Same delivery and conflict rules as roles | 10, 11 | 2 |
| K10 | Snippet completion: `__complete` can mark its insert text as an LSP snippet with tab stops (`frac{$1}{$2}`); clients without snippet support get the text with the tab stops removed | 11, 1 | 2 |
| K11 | Recovery expansion: `__recover(token_sequence)` lets a macro that reported located errors supply an expansion used only for error recovery. When the evaluation recorded an error, the recovery expansion (if any) is injected instead of nothing; the program stays ill-formed through the reported error, so no valid program changes meaning. Diagnostics from the recovery expansion itself are reported normally (they are real errors in the user's C++, such as a typo in a hole). Each example that declares names or has holes supplies one: a declaration macro declares everything it can (an undefined rule still gets a function), `html!` keeps its holes | 1, 5, 6, 7, 9, 11 | 1 |

When one token carries several records (my call): highlighting uses the role
if there is one, else the K3 entity's kind; hover shows K9 text and the K3
entity's documentation; go-to-definition, document highlight and rename use the
K4 link if there is one (an end tag goes to its start tag; renaming a tag
renames the pair), else the K3 entity. Records still follow the delivery and
disagreement rules of roles.

Rename when clangd cannot see every DSL occurrence (my call, following the
existing quote-token rule in `Rename.cpp`): a rename is refused, with the
location in the message, when an affected file contains the old name in a
macro invocation's raw argument that clangd cannot prove refers to something
else (an invocation whose expansion failed, or whose records disagree).
Occurrences in files the index does not list as affected stay a documented
limit, as for quote bodies.

The papers take K5/K6/K8 into the located-diagnostics paper (positions) and
K1-K4/K7/K9/K10 into the editor paper.

## Slices

- **Slice 0 - examples on today's API.** First the two compiler fixes the
  examples need: G4 (range diagnostics) and G1 (macro/function lookup). Then all
  eleven examples as far as today's API allows, following "Completion while
  typing", and the separate examples build for `args!`. Behaviour, diagnostics
  and editor tests for what works. Each gap found is filed as an issue (beyond
  the K list, or confirming it).
- **Slice 1 - failures and highlighting (K1, K2, K11).**
- **Slice 2 - meaning of DSL tokens and richer completion (K3, K8, K9, K10).**
- **Slice 3 - DSL-local names (K4).**
- **Slice 4 - positions inside string literals (K5, K6).**
- **Slice 5 - completion inside string literals (K7)**, investigation first.
- **Slice 6 - papers.** Examples (compiled against the fork) replace the toy
  ones; revised recommended practice (completion while typing, records on
  macro-reported failure); the role-kind and enum-stability position;
  new facilities; implementation-experience numbers re-gathered on the final
  commit. The papers stay unpublished, placeholder author line.

Each slice ends by updating the examples that use it and re-running their
editor checks.

## Evidence per slice

- Clang lit: `-verify` for each diagnostic row, `-fdiagnostics-parseable-fixits`
  for fix-its, remark output for roles/references/hover, including the
  macro-reported-failure case and a completion-parse case per example.
- libc++ run tests (C++29 only, earlier modes unsupported) for each example's
  values.
- clangd unit tests (semantic highlighting, hover, go-to-definition,
  references, rename, completion, linked editing) against the real libc++
  (TestTU recipe in the #533 notes), one replay scenario per example, stress
  harness cases, and a check in the Neovim headless harness.
- PCH and module variants: a macro defined in a header/module, invoked in the
  main file.
- A fresh-process loop for any parser or Sema change on injected-token paths.
- Cost (my call on the bar): for a large realistic input per example (hundreds
  of elements/rows), the expansion must fit under the default
  `-fconstexpr-steps` (hard requirement), and the clangd rebuild time of that
  file is compared with the same file where the invocation is replaced by a
  plain string. The difference is recorded in the slice's issue; above one
  second, a performance issue is filed and decided before the slice closes.
  "Did you mean" is computed only when an error is reported.
- Gate on the last commit of each slice: check-clang, ClangdTests, the clangd
  lit directory, libc++ C++29 for the touched tests, vocabulary audit for new
  `__x` names.

## Left to the builder

- Where the examples and their support code live (one canonical copy each) and
  how lit, libc++, clangd and the separate examples build reach them without
  copies drifting.
- Table contents (tags, attributes, units, keywords), "did you mean"
  thresholds, exact expansion shapes, the small runtime pieces (`json_lib::value`,
  the regex matcher, the query stub).
- Caps for the new record kinds, following the completion caps; remark formats;
  how clangd resolves a declaration from a K3/K8 record; legend positions of the
  new kinds.
- Order of examples inside slice 0 (smallest first is suggested: `bitflags!`,
  `qty!`, `json!`, then the rest).
- Issue layout (one epic plus one issue per slice is the expectation).

## Calls I made (for the owner to check)

- All eleven examples are in scope. The owner asked for a suite like P4380R1's
  and added `tex!` and `format!`/`println!`, but did not choose among them
  explicitly.
- LSP linked editing is a non-goal.
- K3 takes a `rename_through` flag (set by `sql!` columns, not by `html!` tags
  or `qty!` units).
- When one token has several records: role, then the entity's kind, for
  highlighting; K4 link, then K3 entity, for go-to-definition, highlight and
  rename.
- Rename refuses when an affected file has the old name in a raw argument that
  clangd cannot prove refers elsewhere. This can refuse renames of common names
  (`name`, `id`) that merely appear in a broken invocation; the refusal names
  the location.
- `args!` dashed flags (`--dry-run`) give members with no source position:
  go-to-definition lands on the invocation and rename is refused.
- The cost bar: under the default `-fconstexpr-steps`; added clangd rebuild time
  recorded, over one second triggers a performance issue.
- Slice 0 starts with the two compiler fixes G4 and G1.
- Diagnostics from a recovery expansion are reported normally.

## Owner questions (answered 2026-12-13)

| Question | Chosen | Rejected alternative and why |
|---|---|---|
| Errors in a declaration macro | recovery expansion (K11) | accept the cascade: every later use becomes "undeclared" with no navigation |
| Macro and function with one name (G1) | separate lookups for `name!(...)` and `name(...)` | keep the prototype's rule: `using namespace std;` breaks both `format!` and `std::format` by bare name |
| Third-party libraries | pinned fetch in a separate examples build | vendoring puts third-party code in the fork tree; none at all loses the "output targets an existing library" demonstration |
| HTML tag highlighting | standard `class` kind | a custom `tag` token type needs theme rules outside Neovim and a justification in the papers |
