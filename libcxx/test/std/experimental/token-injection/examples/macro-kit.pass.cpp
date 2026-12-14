//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03 || c++11 || c++14 || c++17 || c++20 || c++23 || c++26

// ADDITIONAL_COMPILE_FLAGS: -I %{libcxx-dir}/../cxx26/examples/macros/include

// RUN: %{build}
// RUN: %{exec} %t.exe

// The helpers shared by the expression-macro examples (macro_kit.h). Each
// probe macro computes a value from its own tokens and returns it as a
// literal, so static_assert checks it.

#include <meta>
#include <optional>
#include <span>
#include <string>
#include <string_view>

#include "macro_kit.h"

// ts = a b c: are a-b and b-c adjacent in the source?
__macro touching_run(std::meta::token_sequence ts) {
  return ^^{ \(macro_kit::touching(ts[0], ts[1]) && macro_kit::touching(ts[1], ts[2])) };
}

// Is the first token's own end the second token's begin?
__macro touching_pair(std::meta::token_sequence ts) {
  return ^^{ \(macro_kit::touching(ts[0], ts[1])) };
}

// The dashed name at the start of ts and the index after it, as "name|index".
__macro dashed(std::meta::token_sequence ts) {
  std::string name;
  std::size_t next = macro_kit::read_dashed_name(ts, 0, name);
  return ^^{ \(std::meta::str_lit(name + "|" + std::to_string(next))) };
}

__macro is_name_probe(std::meta::token_sequence ts) {
  return ^^{ \(macro_kit::is_name(ts[0])) };
}

// String literal tokens: the decoded value, re-quoted as a literal (quote is
// tested below on its own), its length, and whether it decoded at all.
__macro decoded(std::meta::token_sequence ts) {
  std::optional<std::string> v = macro_kit::string_value(ts[0]);
  return ^^{ \(std::meta::tokenize(macro_kit::quote(v ? *v : std::string()))) };
}

__macro decoded_size(std::meta::token_sequence ts) {
  std::optional<std::string> v = macro_kit::string_value(ts[0]);
  return ^^{ \(v ? static_cast<int>(v->size()) : -1) };
}

// quote(string_value(lit)) lexed again and decoded must give the same value.
__macro round_trip(std::meta::token_sequence ts) {
  std::optional<std::string> v = macro_kit::string_value(ts[0]);
  if (!v)
    return ^^{ false };
  std::meta::token_sequence again = std::meta::tokenize(macro_kit::quote(*v));
  std::optional<std::string> w = macro_kit::string_value(again[0]);
  return ^^{ \(w && *w == *v) };
}

// A default-constructed token has no location, and never touches.
__macro locationless(std::meta::token_sequence ts) {
  std::meta::token none{};
  int line = static_cast<int>(std::meta::__x::__token_begin(none).line());
  bool touches = macro_kit::touching(none, none) || macro_kit::touching(none, ts[0]) ||
                 macro_kit::touching(ts[0], none);
  return ^^{ \(line == 0 && !touches) };
}

__macro number(std::meta::token_sequence ts) {
  std::optional<double> v = macro_kit::number_value(ts[0]);
  return ^^{ \(v ? *v : -1.0) };
}

__macro integer(std::meta::token_sequence ts) {
  std::optional<long long> v = macro_kit::integer_value(ts[0]);
  return ^^{ \(v ? *v : -1LL) };
}

__macro completing_probe(std::meta::token_sequence ts) {
  return ^^{ \(macro_kit::completing(ts)) };
}

consteval bool same(const char* a, std::string_view b) { return std::string_view(a) == b; }

static_assert(touching_run!(data-id));
static_assert(touching_pair!(data-id));
static_assert(!touching_pair!(data - id));
static_assert(touching_run!(a-b));
static_assert(!touching_run!(a - b));

static_assert(same(dashed!(aria-label x), "aria-label|3"));
static_assert(same(dashed!(solo x), "solo|1"));
static_assert(same(dashed!(a - b), "a|1"));
static_assert(same(dashed!(utf-8 x), "utf-8|3"));
static_assert(same(dashed!(level-2x-up x), "level-2x-up|5"));
static_assert(same(dashed!(utf - 8), "utf|1"));

static_assert(is_name_probe!(name));
static_assert(is_name_probe!(class));
static_assert(!is_name_probe!(42));
static_assert(!is_name_probe!(+));

consteval bool closest_tests() {
  constexpr std::string_view candidates[] = {"ul", "li", "div"};
  constexpr std::string_view one[] = {"ul"};
  return macro_kit::closest("lu", candidates) == "ul" &&
         macro_kit::closest("xyz", one).empty() &&
         macro_kit::edit_distance("kitten", "sitting") == 3 &&
         macro_kit::edit_distance("", "abc") == 3 &&
         macro_kit::edit_distance("same", "same") == 0;
}
static_assert(closest_tests());

static_assert(same(decoded!("a\"b\n"), "a\"b\n"));
static_assert(same(decoded!(R"x(a)b)x"), "a)b"));
static_assert(same(decoded!("t\tr\rz\\ \'\x41"), "t\tr\rz\\ \'A"));
static_assert(decoded_size!("t\tr\0z\\ \'\x41") == 9);
static_assert(decoded_size!(R"(raw \n)") == 6);
static_assert(decoded_size!("") == 0);
static_assert(decoded_size!(name) == -1);
static_assert(decoded_size!(42) == -1);
static_assert(decoded_size!('a') == -1);
static_assert(decoded_size!(u8"a") == -1);

static_assert(decoded_size!("\001") == 1);
static_assert(decoded_size!("\0001") == 2);
static_assert(decoded_size!("\12") == 1);
static_assert(decoded_size!("\1234") == 2);
static_assert(decoded_size!("\400") == -1);
static_assert(decoded_size!("\x7f") == 1);
static_assert(round_trip!("a\001b"));
static_assert(round_trip!("\0001"));
static_assert(round_trip!("\x7f"));
static_assert(round_trip!("\""));
static_assert(round_trip!("\\"));
static_assert(round_trip!("plain text"));
static_assert(round_trip!("t\tr\r\n\0z"));
static_assert(locationless!(c));

static_assert(number!(9.81) == 9.81);
static_assert(number!(1e3) == 1000.0);
static_assert(number!(2.5e-1) == 0.25);
static_assert(number!(4ac) == -1.0);
static_assert(number!(name) == -1.0);
static_assert(integer!(42) == 42);
static_assert(integer!(4ac) == -1);

consteval bool quote_tests() {
  return macro_kit::quote("a\"b") == "\"a\\\"b\"" &&
         macro_kit::quote("") == "\"\"" &&
         macro_kit::quote("x\ny\\") == "\"x\\ny\\\\\"";
}
static_assert(quote_tests());

static_assert(!completing_probe!(a b));

int main(int, char**) { return 0; }
