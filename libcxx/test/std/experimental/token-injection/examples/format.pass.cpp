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

// format!: a format string with names in its braces becomes one std::format
// call whose arguments are each evaluated once
// (cxx26/examples/macros/include/format.h).

#include <algorithm>
#include <cstdio>
#include <format>
#include <string>
#include <type_traits>
#include <utility>

#include "format.h"
#include "html.h"

static_assert(std::is_same_v<decltype(format!("x")), std::string>);

int failures = 0;
void check(bool ok, const char* what) {
  if (!ok) {
    std::fprintf(stderr, "FAILED: %s\n", what);
    ++failures;
  }
}
#define CHECK(c) check((c), #c)

struct U {
  std::string name;
};

template <class T>
std::string show(T v) {
  return format!("<{v}>");
}

constexpr std::string constant() {
  int n = 7;
  return format!("{n}-{}", n + 1);
}
static_assert(constant() == "7-8");

int main(int, char**) {
  std::string name = "Ann";
  double total = 12.5;
  int count = 3, x = 2;
  U u{"Bo"};

  CHECK(format!("Hello {name}, you owe {total:.2f} ({count} items)") == "Hello Ann, you owe 12.50 (3 items)");
  CHECK(format!("{0} + {0} = {1}", x, 2 * x) == "2 + 2 = 4");
  CHECK(format!("{} {}", 1, 2) == "1 2");
  CHECK(format!("{n} new {kind}", n = 5, kind = std::string("mails")) == "5 new mails");
  CHECK(format!("{{{count}}}") == "{3}");
  CHECK(format!("{name:?}") == "\"Ann\"");
  CHECK(format!("{u.name}") == "Bo");

  // Each argument is evaluated once, whatever the number of placeholders.
  int calls = 0;
  auto f = [&] { return ++calls; };
  CHECK(format!("{0}{0}", f()) == "11" && calls == 1);
  calls = 0;
  CHECK(format!("{n}{n}{n}", n = f()) == "111" && calls == 1);
  CHECK(format!("{count}{count}{count:>3}") == "33  3");

  // A named argument wins over a capture of the same name; a named argument
  // may be an expression with commas in parentheses or braces.
  CHECK(format!("{count}", count = 9) == "9");
  CHECK(format!("{p}", p = (std::pair<int, int>{1, 2}).first) == "1");
  CHECK(format!("{}", std::max({1, 5, 3})) == "5");

  // Specs are std::format's, with an argument as the width.
  CHECK(format!("[{count:>{w}}]", w = 5) == "[    3]");
  CHECK(format!("[{:*^{}}]", "ab", 6) == "[**ab**]");
  CHECK(format!("{count:#x} {total:e}") == "0x3 1.250000e+01");

  // Templates, the empty string, non-ASCII text, a raw string, escapes.
  CHECK(show(5) == "<5>");
  CHECK(show(std::string("s")) == "<s>");
  CHECK(format!("") == "");
  CHECK(format!("Größe: {count} ✓") == "Größe: 3 ✓");
  CHECK(format!(R"(raw {count}\n)") == "raw 3\\n");
  CHECK(format!("tab\t{count}\n") == "tab\t3\n");
  CHECK(format!("{}", 1,) == "1");

  // Nested in html!.
  CHECK(html!(<p>{ format!("{count} items") }</p>) == "<p>3 items</p>");

  // G1: a macro and a function of one name, with the name's namespace in scope.
  {
    using namespace std;
    CHECK(format!("{count}") == "3");
    CHECK(format("{}", count) == "3");
  }

  return failures;
}
