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

// tr!: a message key looked up in a catalog at compile time becomes one
// std::format call whose arguments are each evaluated once
// (cxx26/examples/macros/include/tr.h).

#include <cstdio>
#include <string>
#include <type_traits>

#include "tr.h"

inline constexpr i18n::catalog messages = {
    {"greeting.hello", "Hello, {name}!"},
    {"cart.items", "{count} items in your cart"},
    {"cart.empty", "Your cart is empty"},
    {"cart.twice", "{n} and {n}"},
    {"cart.pair", "{a} then {b}"},
    {"cart.braces", "{{{count}}}"},
    {"switch.case", "keywords {x}"},
};

static_assert(std::is_same_v<decltype(tr!<messages>(cart.empty)), std::string>);

int failures = 0;
void check(bool ok, const char* what) {
  if (!ok) {
    std::fprintf(stderr, "FAILED: %s\n", what);
    ++failures;
  }
}
#define CHECK(c) check((c), #c)

template <class T>
std::string show(T v) {
  return tr!<messages>(cart.items, count = v);
}

int main(int, char**) {
  CHECK(tr!<messages>(greeting.hello, name = std::string("Ann")) == "Hello, Ann!");
  CHECK(tr!<messages>(cart.items, count = 3) == "3 items in your cart");
  CHECK(tr!<messages>(cart.empty) == "Your cart is empty");

  // Arguments are given by name, in any order.
  CHECK(tr!<messages>(cart.pair, b = 2, a = 1) == "1 then 2");

  // A placeholder used twice reuses one argument, which is evaluated once.
  int counter = 0;
  CHECK(tr!<messages>(cart.twice, n = counter++) == "0 and 0");
  CHECK(counter == 1);
  CHECK(tr!<messages>(cart.twice, n = counter++) == "1 and 1");
  CHECK(counter == 2);

  // An unused argument is a warning, and is still evaluated, once.
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wmacro-located-diagnostics"
  CHECK(tr!<messages>(cart.empty, extra = counter++) == "Your cart is empty");
#pragma clang diagnostic pop
  CHECK(counter == 3);

  // {{ and }} are braces.
  CHECK(tr!<messages>(cart.braces, count = 4) == "{4}");

  // An argument with commas inside brackets, braces and parentheses.
  CHECK(tr!<messages>(cart.items, count = (std::pair<int, int>{1, 2}).first + 1) == "2 items in your cart");

  // A segment may be a keyword.
  CHECK(tr!<messages>(switch.case, x = 1) == "keywords 1");

  // A template, and the macro inside a preprocessor macro argument.
  CHECK(show(5) == "5 items in your cart");
  CHECK(show(std::string("s")) == "s items in your cart");

  // The key and the argument names are not looked up as variables: the same
  // names are ordinary identifiers around the invocation.
  int greeting = 1, name = 2;
  CHECK(tr!<messages>(greeting.hello, name = name + greeting) == "Hello, 3!");

  return failures;
}
