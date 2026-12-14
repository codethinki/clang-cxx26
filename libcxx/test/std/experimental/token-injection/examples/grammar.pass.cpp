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

// grammar!: a PEG written as tokens becomes a parser for it, a struct and a
// parse function per rule (cxx26/examples/macros/include/grammar.h).

#include <cstddef>
#include <cstdio>
#include <memory>
#include <optional>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <variant>
#include <vector>

#include "grammar.h"

// The calc grammar of the design.
grammar!(calc {
  expr   = term (("+" / "-") term)*;
  term   = factor (("*" / "/") factor)*;
  factor = number / "(" expr ")";
  number = ['0'-'9']+;
});

// Rules that hold each other by value, defined before the rules they hold; a
// rule that reaches itself through another and one that refers to itself; a
// choice that commits; greedy repetition; a class of single characters and
// ranges; an optional part; an empty literal; no whitespace. (One grammar
// each: a rule no start rule reaches is a warning.)
grammar!(chain {
  top    = middle "x";
  middle = bottom "y";
  bottom = "z";
});
grammar!(cycle {
  loop1 = "(" loop2? ")";
  loop2 = loop1 loop1?;
});
grammar!(nested { nest = "[" nest? "]"; });
grammar!(committed { commit = ("a" / "ab") "c"; });
grammar!(greedy { all = "a"* "a"; });
grammar!(signed_number {
  sign   = ['+' '-'] digits;
  digits = ['0'-'9' 'a'-'f' '_']+;
});
grammar!(optional_k { maybe = "k"? "v"; });
grammar!(nothing { empty = ""; });

// A declaration macro works inside a namespace, and two grammars may use the
// same rule names.
namespace app {
grammar!(other { expr = "e"; });
}

// ---------------------------------------------------- the generated types ----

// `number` cannot reach `factor`; `expr` can.
static_assert(std::is_same_v<decltype(calc::factor::value),
                             std::variant<calc::number, std::tuple<std::string_view, std::unique_ptr<calc::expr>,
                                                                   std::string_view>>>);
static_assert(std::is_same_v<decltype(calc::number::value), std::vector<std::string_view>>);
static_assert(std::is_same_v<decltype(calc::number::text), std::string_view>);
// `term` can reach `expr` (through factor), so `expr` holds it by pointer, and
// `factor` can reach `term`.
static_assert(std::is_same_v<
              decltype(calc::expr::value),
              std::tuple<std::unique_ptr<calc::term>,
                         std::vector<std::tuple<std::variant<std::string_view, std::string_view>,
                                                std::unique_ptr<calc::term>>>>>);
static_assert(std::is_same_v<decltype(calc::term::value),
                             std::tuple<std::unique_ptr<calc::factor>,
                                        std::vector<std::tuple<std::variant<std::string_view, std::string_view>,
                                                               std::unique_ptr<calc::factor>>>>>);
static_assert(std::is_same_v<decltype(calc::parse_expr("")), std::optional<calc::expr>>);
static_assert(std::is_same_v<decltype(calc::parse_number("")), std::optional<calc::number>>);

// A rule that nothing reaches is held by value; a one-element sequence is its
// element, never a 1-tuple.
static_assert(std::is_same_v<decltype(chain::top::value), std::tuple<chain::middle, std::string_view>>);
static_assert(std::is_same_v<decltype(chain::middle::value), std::tuple<chain::bottom, std::string_view>>);
static_assert(std::is_same_v<decltype(chain::bottom::value), std::string_view>);
// A cycle through two rules: each holds the other through a pointer; a rule
// that refers to itself holds itself so.
static_assert(std::is_same_v<decltype(nested::nest::value),
                             std::tuple<std::string_view, std::optional<std::unique_ptr<nested::nest>>,
                                        std::string_view>>);
static_assert(std::is_same_v<decltype(cycle::loop1::value),
                             std::tuple<std::string_view, std::optional<std::unique_ptr<cycle::loop2>>,
                                        std::string_view>>);
static_assert(std::is_same_v<decltype(cycle::loop2::value),
                             std::tuple<std::unique_ptr<cycle::loop1>, std::optional<std::unique_ptr<cycle::loop1>>>>);
static_assert(std::is_same_v<decltype(signed_number::sign::value), std::tuple<std::string_view, signed_number::digits>>);
static_assert(std::is_same_v<decltype(optional_k::maybe::value), std::tuple<std::optional<std::string_view>, std::string_view>>);

// ------------------------------------------------------------- run time ----

int failures = 0;
void check(bool ok, const char* what) {
  if (!ok) {
    std::fprintf(stderr, "FAILED: %s\n", what);
    ++failures;
  }
}
#define CHECK(c) check((c), #c)

int main(int, char**) {
  {
    auto t = calc::parse_expr("1+2*3");
    CHECK(t.has_value() && t->text == "1+2*3");
    // `+ term`: one in the repetition, and the second term is "2*3".
    CHECK(std::get<1>(t->value).size() == 1);
    CHECK(std::get<1>(std::get<1>(t->value)[0])->text == "2*3");
    // The choice index tells which operator matched, and the text is its.
    CHECK(std::get<0>(std::get<1>(t->value)[0]).index() == 0);
    CHECK(std::get<0>(std::get<0>(std::get<1>(t->value)[0])) == "+");
    CHECK(std::get<0>(t->value)->text == "1");
  }
  {
    auto t = calc::parse_expr("1-2");
    CHECK(t.has_value());
    CHECK(std::get<0>(std::get<1>(t->value)[0]).index() == 1);
    CHECK(std::get<1>(std::get<0>(std::get<1>(t->value)[0])) == "-");
  }
  CHECK(calc::parse_expr("(1+2)*3").has_value());
  CHECK(calc::parse_expr("((7))").has_value());
  CHECK(calc::parse_expr("12*(34-5)/6+7").has_value());
  CHECK(!calc::parse_expr("1+").has_value());
  CHECK(!calc::parse_expr("").has_value());
  // There is no implicit whitespace, and all of the input must be consumed.
  CHECK(!calc::parse_expr("1 + 2").has_value());
  CHECK(!calc::parse_expr("1+2)").has_value());
  CHECK(!calc::parse_expr("(1+2").has_value());
  // Another rule is a start of its own.
  CHECK(calc::parse_number("2024").has_value() && calc::parse_number("2024")->text == "2024");
  CHECK(!calc::parse_number("20x4").has_value());
  CHECK(calc::parse_factor("(1)").has_value() && calc::parse_factor("(1)")->value.index() == 1);
  CHECK(calc::parse_factor("1").has_value() && calc::parse_factor("1")->value.index() == 0);
  CHECK(std::get<0>(calc::parse_factor("42")->value).text == "42");
  CHECK(std::get<0>(calc::parse_factor("42")->value).value.size() == 2);

  // By value: the text each rule matched.
  {
    auto t = chain::parse_top("zyx");
    CHECK(t.has_value() && t->text == "zyx");
    CHECK(std::get<0>(t->value).text == "zy");
    CHECK(std::get<0>(std::get<0>(t->value).value).text == "z");
    CHECK(!chain::parse_top("zy").has_value());
  }
  // A cycle through two rules, and a rule that refers to itself.
  CHECK(cycle::parse_loop1("()").has_value());
  CHECK(cycle::parse_loop1("(())").has_value());
  CHECK(cycle::parse_loop1("(()())").has_value());
  CHECK(!cycle::parse_loop1("(()").has_value());
  CHECK(cycle::parse_loop2("()()").has_value());
  CHECK(nested::parse_nest("[[[]]]").has_value());
  CHECK(!nested::parse_nest("[[]").has_value());
  CHECK(std::get<1>(nested::parse_nest("[[]]")->value).has_value() &&
        (*std::get<1>(nested::parse_nest("[[]]")->value))->text == "[]");
  // An ordered choice commits to the first alternative that succeeds.
  CHECK(!committed::parse_commit("abc").has_value());
  CHECK(committed::parse_commit("ac").has_value());
  // `*` is greedy and does not give back.
  CHECK(!greedy::parse_all("aaa").has_value());
  CHECK(!greedy::parse_all("a").has_value());
  // A class holds ranges and single characters; one character per match.
  CHECK(signed_number::parse_sign("+19").has_value());
  CHECK(signed_number::parse_sign("-a_f").has_value());
  CHECK(!signed_number::parse_sign("*1").has_value());
  CHECK(!signed_number::parse_sign("+g").has_value());
  CHECK(!signed_number::parse_sign("+").has_value());
  CHECK(signed_number::parse_sign("-a_f")->text == "-a_f");
  CHECK(std::get<0>(signed_number::parse_sign("-1")->value) == "-");
  // `?` takes the part if it is there.
  CHECK(optional_k::parse_maybe("kv").has_value() && std::get<0>(optional_k::parse_maybe("kv")->value).has_value());
  CHECK(optional_k::parse_maybe("v").has_value() && !std::get<0>(optional_k::parse_maybe("v")->value).has_value());
  CHECK(!optional_k::parse_maybe("k").has_value());
  // An empty literal matches the empty input.
  CHECK(nothing::parse_empty("").has_value());
  CHECK(!nothing::parse_empty("x").has_value());
  CHECK(app::other::parse_expr("e").has_value());

  return failures != 0;
}
