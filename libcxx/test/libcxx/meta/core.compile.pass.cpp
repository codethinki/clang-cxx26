//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17, c++20, c++23

// <__meta/core.h>

// The header with the functions that ask the compiler about types works without
// <meta> and any other header.

#include <__meta/core.h>

#ifdef _LIBCPP_META
#  error "<__meta/core.h> must not include <meta>"
#endif

struct Incomplete;
struct Base {};
struct Derived : Base {
  Derived(int) noexcept;
  int i;
};
enum class Enum : short {};

static_assert(std::meta::is_class_type(^^Derived) && !std::meta::is_empty_type(^^Derived));
static_assert(std::meta::is_nothrow_copy_constructible_type(^^Derived));
static_assert(!std::meta::is_default_constructible_type(^^Derived));
static_assert(std::meta::is_base_of_type(^^Base, ^^Derived) && std::meta::is_convertible_type(^^int, ^^Derived));
static_assert(std::meta::extent(^^int[2][3], 1) == 3 && std::meta::rank(^^int[2][3]) == 2);
static_assert(!std::meta::is_complete_type(^^Incomplete));

template <class T>
using decayed = [:std::meta::decay(^^T):];
static_assert(__is_same(decayed<const Enum&>, Enum) && __is_same(decayed<int[2]>, int*));

// clang-format off
template <class T>
concept has_underlying_type = requires { typename [:std::meta::underlying_type(^^T):]; };
// clang-format on
static_assert(has_underlying_type<Enum> && !has_underlying_type<int> && !has_underlying_type<Incomplete>);

// There is no std::meta::exception, so a failing call is not a constant expression.
template <class T, bool = std::meta::is_empty_type(^^T)>
constexpr bool answers(int) {
  return true;
}
template <class T>
constexpr bool answers(...) {
  return false;
}
static_assert(answers<Base>(0) && answers<Derived>(0) && !answers<Incomplete>(0));
