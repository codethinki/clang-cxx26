//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17, c++20, c++23

// A class template specialization only declares its scoped member enumerations.
// The reflection functions that need the enumerators have to define them.

#include <meta>

using namespace std::meta;

template <int N>
struct Class {
  enum class Scoped : short { a = N, b };
  enum Unscoped { c };
  enum class DefinedLater : int;
  enum class NeverDefined : int;
  enum class Specialized : int { d };
};
template <int N>
enum class Class<N>::DefinedLater : int {
  e,
  f,
  g
};
template <>
enum class Class<7>::Specialized : int;

static_assert(enumerators_of(^^Class<1>::Scoped).size() == 2);
constexpr info scoped = ^^Class<2>::Scoped;
static_assert(extract<Class<2>::Scoped>(enumerators_of(scoped)[1]) == Class<2>::Scoped(3));
static_assert(is_enumerable_type(^^Class<3>::Scoped));
static_assert(is_enumerable_type(^^Class<3>::Unscoped));
static_assert(enumerators_of(^^Class<4>::DefinedLater).size() == 3);
static_assert(!is_enumerable_type(^^Class<5>::NeverDefined));
static_assert(is_enumerable_type(^^Class<6>::Specialized));
static_assert(!is_enumerable_type(^^Class<7>::Specialized));

int main(int, char**) { return 0; }
