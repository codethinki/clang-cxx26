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

// regex!: a pattern string becomes a matcher written as C++ for that pattern
// (cxx26/examples/macros/include/regex.h). Every case below is checked against
// std::regex (ECMAScript) on the same input: libc++'s grammar has no named
// groups, so each pattern P is paired with a pattern Q where (?<name> is (
// and \k<name> is \N, and groups are compared by index.

#include <cstddef>
#include <cstdio>
#include <optional>
#include <regex>
#include <string>
#include <string_view>
#include <type_traits>

#include "regex.h"

int failures = 0;
void check(bool ok, const char* what) {
  if (!ok) {
    std::fprintf(stderr, "FAILED: %s\n", what);
    ++failures;
  }
}
#define CHECK(c) check((c), #c)

// The inputs of every pattern.
const char* const inputs[] = {"2026-12-13", "abcbd", "ad", "a@b.com", "aa-aa", "aa-a", "xyz", "x1", ""};

// What std::regex says about a pattern and an input: whether it matches the
// whole input (or, for search, somewhere in it), and the text of each group.
struct oracle {
  bool matched = false;
  std::string whole;
  std::string group[8];
};

oracle ask(const char* q, const std::string& s, bool search) {
  oracle o;
  std::smatch m;
  std::regex re(q, std::regex::ECMAScript);
  o.matched = search ? std::regex_search(s, m, re) : std::regex_match(s, m, re);
  if (o.matched) {
    o.whole = m[0].str();
    for (std::size_t i = 1; i < m.size() && i < 8; ++i)
      o.group[i] = m[i].str();
  }
  return o;
}

// The result of a matcher equals the oracle's: the same answer and the same
// text of the whole match; `groups` compares the named groups by index.
template <class R, class Groups>
void same(const std::optional<R>& got, const oracle& want, const char* q, const std::string& s, const char* how,
          Groups groups) {
  const bool ok = got.has_value() == want.matched && (!got || (got->whole == want.whole && groups(*got, want)));
  if (!ok) {
    std::fprintf(stderr, "FAILED: %s %s on \"%s\"\n", how, q, s.c_str());
    ++failures;
  }
}

// Inputs for the patterns beyond the brief's.
const char* const more_inputs[] = {"",     "a",    "b",   "ab",   "ba",   "aab",  "aaab", "abcd", "abac",
                                   "abab", "ac",   "a1",  "ab12", "1",    "a-b",  "a.b",  "3.14", " a-b",
                                   "x",    "aaaa", "abb", "bab",  "-a-",  "a\nb"};

#define COMPARE(PATTERN, Q, GROUPS) COMPARE_ON(inputs, PATTERN, Q, GROUPS)
#define COMPARE_ON(INPUTS, PATTERN, Q, GROUPS)                                           \
  for (const char* in : INPUTS) {                                                        \
    const std::string s = in;                                                            \
    const auto m = regex!(PATTERN);                                                      \
    same(m.match(s), ask(Q, s, false), Q, s, "match", GROUPS);                           \
    same(m.search(s), ask(Q, s, true), Q, s, "search", GROUPS);                          \
  }

// The generated struct of a pattern with named groups: whole, then one
// string_view per group, in pattern order.
static_assert(std::is_same_v<decltype(regex!(R"((?<year>\d{4})-(?<month>\d{2}))").match("")->year), std::string_view>);
static_assert(std::is_same_v<decltype(regex!("a").match("a")->whole), std::string_view>);
// Each invocation has its own type.
static_assert(!std::is_same_v<decltype(regex!("a")), decltype(regex!("a"))>);

int main(int, char**) {
  // match and search give an optional of the invocation's struct.
  {
    const auto m = regex!("a");
    static_assert(std::is_same_v<decltype(m.match("")), std::optional<std::remove_cvref_t<decltype(*m.match(""))>>>);
    static_assert(std::is_same_v<decltype(m.search("")), decltype(m.match(""))>);
  }

  // The date: three named groups.
  COMPARE(R"((?<year>\d{4})-(?<month>\d{2})-(?<day>\d{2}))", R"((\d{4})-(\d{2})-(\d{2}))",
          [](const auto& r, const oracle& w) { return r.year == w.group[1] && r.month == w.group[2] && r.day == w.group[3]; });
  // A backreference by name.
  COMPARE(R"((?<x>a+)-\k<x>)", R"((a+)-\1)", [](const auto& r, const oracle& w) { return r.x == w.group[1]; });
  // Unnamed groups, alternation in a repetition, anchors, a negated class.
  COMPARE("a(b|c)*d", "a(b|c)*d", [](const auto&, const oracle&) { return true; });
  COMPARE(R"(^\w+@\w+\.com$)", R"(^\w+@\w+\.com$)", [](const auto&, const oracle&) { return true; });
  COMPARE("[^0-9]{2,3}", "[^0-9]{2,3}", [](const auto&, const oracle&) { return true; });

  // Backtracking into an earlier choice, nested repetition, a group that keeps
  // its last iteration or did not take part, classes, ranges and escapes.
  const auto none = [](const auto&, const oracle&) { return true; };
  COMPARE_ON(more_inputs, "(a|ab)(c|bcd)(d*)", "(a|ab)(c|bcd)(d*)", none);
  COMPARE_ON(more_inputs, "(?:a|ab)*c", "(?:a|ab)*c", none);
  COMPARE_ON(more_inputs, "(?:a|b)*b?a{1,2}", "(?:a|b)*b?a{1,2}", none);
  COMPARE_ON(more_inputs, "^(?:a*)*$", "^(?:a*)*$", none);
  COMPARE_ON(more_inputs, "a*a*a*b", "a*a*a*b", none);
  COMPARE_ON(more_inputs, R"([\d.]+)", R"([\d.]+)", none);
  COMPARE_ON(more_inputs, R"([a-c-]+)", R"([a-c-]+)", none);
  COMPARE_ON(more_inputs, R"(\s?\S\W\D?)", R"(\s?\S\W\D?)", none);
  COMPARE_ON(more_inputs, R"(.-.|a.b)", R"(.-.|a.b)", none);
  COMPARE_ON(more_inputs, "(?:)", "(?:)", none);
  COMPARE_ON(more_inputs, "a|b|", "a|b|", none);
  COMPARE_ON(more_inputs, R"((?<p>a*)(?<q>a*)b)", R"((a*)(a*)b)",
             [](const auto& r, const oracle& w) { return r.p == w.group[1] && r.q == w.group[2]; });
  COMPARE_ON(more_inputs, R"((?<s>.*)(?<d>\d))", R"((.*)(\d))",
             [](const auto& r, const oracle& w) { return r.s == w.group[1] && r.d == w.group[2]; });
  COMPARE_ON(more_inputs, R"((?<a>a|(?<b>b))+)", R"((a|(b))+)",
             [](const auto& r, const oracle& w) { return r.a == w.group[1] && r.b == w.group[2]; });
  COMPARE_ON(more_inputs, R"((?<l>a|ab)(?<m>c|bcd)(?<n>d*))", R"((a|ab)(c|bcd)(d*))",
             [](const auto& r, const oracle& w) { return r.l == w.group[1] && r.m == w.group[2] && r.n == w.group[3]; });
  COMPARE_ON(more_inputs, R"((?<x>a|b)\k<x>)", R"((a|b)\1)", [](const auto& r, const oracle& w) { return r.x == w.group[1]; });

  // The values, not only the agreement.
  {
    const auto m = regex!(R"((?<year>\d{4})-(?<month>\d{2})-(?<day>\d{2}))").match("2026-12-13");
    CHECK(m.has_value());
    CHECK(m->whole == "2026-12-13");
    CHECK(m->year == "2026");
    CHECK(m->month == "12");
    CHECK(m->day == "13");
    CHECK(!regex!(R"((?<year>\d{4})-(?<month>\d{2})-(?<day>\d{2}))").match("2026-12-1x"));
  }
  CHECK(regex!(R"((?<year>\d{4}))").search("in 2026!")->year == "2026");
  CHECK(regex!(R"((?<year>\d{4}))").search("in 2026!")->whole == "2026");
  CHECK(!regex!(R"((?<year>\d{4}))").search("in 26!"));
  CHECK(!regex!(R"((?<year>\d{4}))").match("in 2026!"));

  // The empty pattern matches the empty string (and the empty prefix of anything).
  CHECK(regex!("").match("").has_value());
  CHECK(!regex!("").match("a").has_value());
  CHECK(regex!("").search("abc").has_value());
  CHECK(regex!("").search("abc")->whole.empty());

  // The same pattern again: a fresh matcher each time.
  CHECK(regex!("a+").match("aaa").has_value());
  CHECK(regex!("a+").match("aaa")->whole == "aaa");

  // Only the cases the oracle agrees with, beyond the brief's.
  CHECK(regex!("(a|ab)(c|bcd)(d*)").match("abcd").has_value());
  CHECK(regex!("(?:a|ab)*c").match("abac").has_value());
  CHECK(!regex!("(?:a|ab)*c").match("abab").has_value());
  CHECK(regex!("a{2}").match("aa").has_value() && !regex!("a{2}").match("aaa").has_value());
  CHECK(regex!("a{2,}").match("aaaaa").has_value() && !regex!("a{2,}").match("a").has_value());
  CHECK(regex!("a?b").match("b").has_value() && regex!("a?b").match("ab").has_value());
  CHECK(regex!("[a-c]+").match("abcabc").has_value() && !regex!("[a-c]+").match("abd").has_value());
  CHECK(regex!(R"([\d.]+)").match("3.14").has_value());
  CHECK(regex!(R"(\s\S\W\D)").match(" a-b").has_value());
  CHECK(regex!(R"(\.\*\+\?\(\)\[\]\{\}\|\^\$\\)").match(".*+?()[]{}|^$\\").has_value());
  CHECK(regex!("a.c").match("abc").has_value() && !regex!("a.c").match("a\nc").has_value());
  CHECK(regex!("(?:ab)+").match("ababab").has_value());
  CHECK(regex!("(a*)*b").match("aab").has_value());
  CHECK(!regex!("^a").search("ba").has_value() && regex!("a$").search("ba").has_value());
  CHECK(regex!("a|b|").match("").has_value());
  // A group keeps its last iteration, and a group that did not take part is empty.
  {
    const auto m = regex!(R"((?<a>a|(?<b>b))+)").match("ba");
    CHECK(m && m->a == "a" && m->b == "");
    const auto n = regex!(R"((?<p>x)|(?<q>y))").match("y");
    CHECK(n && n->p == "" && n->q == "y");
    // A backreference to a group that did not take part matches the empty string.
    CHECK(regex!(R"((?:(?<g>a)|b)\k<g>c)").match("bc").has_value());
    CHECK(regex!(R"((?:(?<g>a)|b)\k<g>c)").match("aac").has_value());
  }
  // Greedy, and backtracking into an earlier choice when the rest fails.
  {
    const auto m = regex!(R"((?<first>a*)(?<second>a*)b)").match("aaab");
    CHECK(m && m->first == "aaa" && m->second == "");
    const auto k = regex!(R"((?<s>.*)(?<last>\d))").match("ab12");
    CHECK(k && k->s == "ab1" && k->last == "2");
  }

  // The constant evaluator runs the generated matcher too.
  static_assert(regex!(R"(\d+)").match("2026").has_value());
  static_assert(!regex!(R"(\d+)").match("20x6").has_value());
  static_assert(regex!(R"((?<n>\d+))").search("ab 42")->n == "42");

  // A long input does not exhaust the stack.
  {
    const std::string long_input(20000, 'a');
    CHECK(regex!("a*").match(long_input).has_value());
    CHECK(regex!("(?:a|b)*").match(long_input.substr(0, 2000)).has_value());
  }

  return failures;
}
