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

// json!: JSON-like tokens become a typed C++ value (structs generated per
// invocation, std::array / std::tuple, C++ expressions as values), and
// json_lib::dump writes it back by reflection
// (cxx26/examples/macros/include/json.h).

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>

#include "json.h"

// ---------------------------------------------------- the produced types ----

static_assert(std::is_same_v<decltype(json!({"mix": [1, "a", true]}).mix),
                             std::tuple<std::int64_t, std::string_view, bool>>);
static_assert(std::is_same_v<decltype(json!([1, 2, 3])), std::array<std::int64_t, 3>>);
static_assert(std::is_same_v<decltype(json!({"n": null}).n), std::nullptr_t>);
static_assert(std::is_same_v<decltype(json!({"d": 2.5}).d), double>);
static_assert(std::is_same_v<decltype(json!({"d": 1e3}).d), double>);
static_assert(std::is_same_v<decltype(json!({"s": "x"}).s), std::string_view>);
static_assert(std::is_same_v<decltype(json!({"b": false}).b), bool>);
static_assert(std::is_same_v<decltype(json!({"neg": -4}).neg), std::int64_t>);
static_assert(std::is_same_v<decltype(json!({"neg": -4.5}).neg), double>);
// An array of arrays of one type is an array of arrays.
static_assert(std::is_same_v<decltype(json!([[1, 2], [3, 4]])),
                             std::array<std::array<std::int64_t, 2>, 2>>);
// An array of objects is a tuple (each object is its own struct), even of one.
static_assert(std::tuple_size_v<decltype(json!([{"a": 1}, {"a": 2}]))> == 2);
static_assert(std::tuple_size_v<decltype(json!([{"a": 1}]))> == 1);
static_assert(!std::is_same_v<decltype(json!([{"a": 1}])), std::array<decltype(json!({"a": 1})), 1>>);
// An empty array is an empty tuple, an empty object an empty struct.
static_assert(std::is_same_v<decltype(json!([])), std::tuple<>>);
static_assert(std::is_empty_v<decltype(json!({}))>);
// A C++ expression is a value whose type is the decayed type of the expression.
static_assert(std::is_same_v<decltype(json!({"e": 1 + 2}).e), int>);
static_assert(std::is_same_v<decltype(json!({"e": 1.5f * 2}).e), float>);
// The keys are members: '-' and ' ' become '_'.
static_assert(requires { json!({"a-b c": 1}).a_b_c; });
// The member carries its original key as an annotation.
static_assert(std::meta::annotations_of_with_type(
                  std::meta::nonstatic_data_members_of(^^decltype(json!({"a-b": 1})),
                                                       std::meta::access_context::unchecked())[0],
                  ^^json_lib::key)
                  .size() == 1);

int failures = 0;
void check(bool ok, const char* what) {
  if (!ok) {
    std::fprintf(stderr, "FAILED: %s\n", what);
    ++failures;
  }
}
#define CHECK(c) check((c), #c)

int main(int, char**) {
  std::string cert_path = "/etc/c.pem";
  auto cfg = json!({ "port": 8080, "hosts": ["alpha", "beta"], "tls": { "enabled": true, "cert": cert_path }, "content-type": "text/html" });
  CHECK(cfg.port == 8080);
  static_assert(std::is_same_v<decltype(cfg.port), std::int64_t>);
  static_assert(std::is_same_v<decltype(cfg.hosts), std::array<std::string_view, 2>>);
  CHECK(cfg.hosts[0] == "alpha");
  CHECK(cfg.hosts[1] == "beta");
  CHECK(cfg.tls.enabled);
  CHECK(cfg.tls.cert == "/etc/c.pem");
  static_assert(std::is_same_v<decltype(cfg.tls.cert), std::string>);
  CHECK(cfg.content_type == "text/html");
  CHECK(json_lib::dump(cfg) ==
        R"({"port":8080,"hosts":["alpha","beta"],"tls":{"enabled":true,"cert":"/etc/c.pem"},"content-type":"text/html"})");

  // The array, tuple and null cases, at run time too.
  auto mixed = json!({"mix": [1, "a", true]});
  CHECK(std::get<0>(mixed.mix) == 1 && std::get<1>(mixed.mix) == "a" && std::get<2>(mixed.mix));
  CHECK(json!([1, 2, 3])[2] == 3);
  CHECK(json!({"n": null}).n == nullptr);
  CHECK(json_lib::dump(mixed) == R"({"mix":[1,"a",true]})");
  CHECK(json_lib::dump(json!([1, 2, 3])) == "[1,2,3]");
  CHECK(json_lib::dump(json!({"n": null})) == R"({"n":null})");

  // Non-ASCII text passes through; the empty cases.
  CHECK(json_lib::dump(json!({"name": "Zoë"})) == R"({"name":"Zoë"})");
  CHECK(json_lib::dump(json!({})) == "{}");
  CHECK(json_lib::dump(json!([])) == "[]");

  // Strings are escaped on output: '"', '\\' and control characters.
  CHECK(json_lib::dump(json!({"s": "a\"b\\c\nd\te"})) == R"({"s":"a\"b\\c\u000ad\u0009e"})");

  // Numbers: integers, doubles (std::format "{}"), negatives.
  CHECK(json_lib::dump(json!({"i": -7, "d": 2.5, "z": 0, "big": 9000000000})) ==
        R"({"i":-7,"d":2.5,"z":0,"big":9000000000})");

  // Values may be any C++ expression, up to the next ',' outside brackets.
  int base = 40;
  auto exprs = json!({"sum": base + 2, "call": std::string("x").size(), "cond": base > 3 ? "big" : "small",
                      "paren": (std::pair<int, int>{1, 2}).second});
  CHECK(exprs.sum == 42);
  CHECK(exprs.call == 1);
  CHECK(std::string_view(exprs.cond) == "big");
  CHECK(exprs.paren == 2);
  CHECK(json_lib::dump(json!({"sum": base + 2, "str": std::string("hi")})) == R"({"sum":42,"str":"hi"})");

  // Nested arrays and objects: deep, mixed, in arrays.
  auto deep = json!({"a": {"b": {"c": [1, {"d": [true, null]}]}}});
  CHECK(std::get<0>(deep.a.b.c) == 1);
  CHECK(std::get<0>(std::get<1>(deep.a.b.c).d));
  CHECK(json_lib::dump(deep) == R"({"a":{"b":{"c":[1,{"d":[true,null]}]}}})");
  CHECK(json_lib::dump(json!([{"x": 1}, {"x": 2, "y": [3]}])) == R"([{"x":1},{"x":2,"y":[3]}])");
  CHECK(json_lib::dump(json!([[1, 2], [3, 4]])) == "[[1,2],[3,4]]");

  // An invocation inside a preprocessor macro argument, with commas.
  CHECK(json!({"a": 1, "b": 2}).b == 2);
  return failures;
}
