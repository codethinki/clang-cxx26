//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17, c++20

// template<class T2> friend constexpr bool operator==(const expected& x, const T2& v);

#include <cassert>
#include <concepts>
#include <expected>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include "test_comparisons.h"
#include "test_macros.h"

#if TEST_STD_VER >= 26
// https://wg21.link/P3379R0
static_assert(HasOperatorEqual<std::expected<int, int>, int>);
static_assert(HasOperatorEqual<std::expected<int, int>, EqualityComparable>);
static_assert(!HasOperatorEqual<std::expected<int, int>, NonComparable>);
#endif

enum class Error { some };

constexpr bool test() {
  // x.has_value()
  {
    const std::expected<EqualityComparable, int> e1(std::in_place, 5);
    int i2 = 10;
    int i3 = 5;
    assert(e1 != i2);
    assert(e1 == i3);
  }

  // !x.has_value()
  {
    const std::expected<EqualityComparable, int> e1(std::unexpect, 5);
    int i2 = 10;
    int i3 = 5;
    assert(e1 != i2);
    assert(e1 != i3);
  }

  // Regression test for https://llvm.org/PR160431: the constraint of this overload would recurse when ADL on the
  // comparison found the same hidden friend, because the operand converts to std::expected.
  {
    std::pair<int, std::expected<int, int>> p1, p2;
    assert(p1 == p2);
  }
  {
    std::pair<std::string_view, std::expected<double, Error>> p1("a", 1.0), p2("a", std::unexpected(Error::some));
    assert(p1 == p1);
    assert(p1 != p2);
  }
  {
    std::vector<std::expected<double, Error>> v = {7.0, std::unexpected(Error::some)};
    assert(v[0] == 7.0 && 7.0 == v[0]);
    assert(v[1] != 7.0 && 7.0 != v[1]);
    assert(v[1] == std::unexpected(Error::some));
    assert(v[0] == v[0] && v[0] != v[1]);
    assert((v == std::vector<std::expected<double, Error>>{7.0, std::unexpected(Error::some)}));
  }

  // The left operand can be an object of a derived class.
  {
    struct Derived : std::expected<int, Error> {
      using expected::expected;
    };
    const Derived d(3);
    assert(d == 3);
    assert(d != 4);
  }

  return true;
}

int main(int, char**) {
  test();
  static_assert(test());
  return 0;
}
