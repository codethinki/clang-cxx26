//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17, c++20

#include <ranges>

#include <algorithm>
#include <cassert>
#include <concepts>
#include <optional>
#include <span>
#include <utility>
#include <vector>

#include "test_macros.h"

struct ShallowConst {
  int* first;
  int* last;
  constexpr int* begin() const { return first; }
  constexpr int* end() const { return last; }
};

constexpr bool test() {
#if TEST_STD_VER >= 26 // optional<T&> and views::as_const(optional) are C++26
  int value = 42;
  std::optional<int&> input(value);

  static_assert(std::same_as<decltype(std::views::as_const(input)), std::optional<const int&>>);
  std::same_as<std::optional<const int&>> decltype(auto) result = std::views::as_const(input);
  static_assert(std::same_as<decltype(*result), const int&>);
  assert(result && *result == 42);
#endif

  int values[] = {1, 2, 3};
  std::span<int> span_input(values);
  static_assert(std::same_as<decltype(std::views::as_const(span_input)), std::span<const int>>);

  std::span<const int> constant_span(values);
  static_assert(std::same_as<decltype(std::views::as_const(constant_span)), std::span<const int>>);

  const std::vector<int> constant_vector(values, values + 3);
  static_assert(std::same_as<decltype(std::views::as_const(constant_vector)),
                             std::ranges::ref_view<const std::vector<int>>>);

  std::ranges::empty_view<int> empty;
  static_assert(std::same_as<decltype(std::views::as_const(empty)), std::ranges::empty_view<const int>>);

  std::vector<int> plain_lvalue(values, values + 3);
  static_assert(std::same_as<decltype(std::views::as_const(plain_lvalue)),
                             std::ranges::ref_view<const std::vector<int>>>);

  std::vector<int> vector_input(values, values + 3);
  std::ranges::ref_view<std::vector<int>> ref(vector_input);
  static_assert(std::same_as<decltype(std::views::as_const(ref)), std::ranges::ref_view<const std::vector<int>>>);

  // Everything else becomes an as_const_view.
  {
    auto test_view = []<class View>(View view) {
      static_assert(std::same_as<decltype(std::views::as_const(view)), std::ranges::as_const_view<View>>);
      static_assert(std::same_as<decltype(std::views::as_const(std::move(view))), std::ranges::as_const_view<View>>);
      static_assert(std::same_as<decltype(view | std::views::as_const), std::ranges::as_const_view<View>>);

      std::same_as<std::ranges::as_const_view<View>> decltype(auto) as_const = std::views::as_const(view);
      static_assert(std::same_as<std::ranges::range_reference_t<decltype(as_const)>, const int&>);
      static_assert(std::ranges::constant_range<decltype(as_const)>);
      assert(std::ranges::equal(as_const, view));

      // An as_const_view already is a constant_range.
      static_assert(std::same_as<decltype(std::views::as_const(as_const)), std::ranges::as_const_view<View>>);
    };
    test_view(std::ranges::subrange(values, values + 3));
    test_view(std::views::drop(plain_lvalue, 1));
    test_view(std::views::filter(plain_lvalue, [](int i) { return i != 2; }));
    test_view(std::views::reverse(plain_lvalue));
    test_view(std::views::stride(plain_lvalue, 2));
    test_view(std::views::take(plain_lvalue, 2));
  }

  // An rvalue container is moved into an owning_view.
  {
    std::same_as<std::ranges::as_const_view<std::ranges::owning_view<std::vector<int>>>> decltype(auto) owning =
        std::views::as_const(std::vector<int>(values, values + 3));
    static_assert(std::same_as<std::ranges::range_reference_t<decltype(owning)>, const int&>);
    assert(std::ranges::equal(owning, values));

    int sum = 0;
    for (const int& i : std::vector<int>(values, values + 3) | std::views::as_const)
      sum += i;
    assert(sum == 6);

    // A constant rvalue container cannot be moved into a view.
    static_assert(!std::invocable<decltype(std::views::as_const), const std::vector<int>>);
    static_assert(!std::invocable<decltype(std::views::as_const), const std::vector<int>&&>);
  }

  // The elements of these views already are constant.
  {
    auto transformed = std::views::transform(plain_lvalue, [](int i) { return i; });
    static_assert(std::same_as<decltype(std::views::as_const(transformed)), decltype(transformed)>);
    auto taken = std::views::take(constant_vector, 2);
    static_assert(std::same_as<decltype(std::views::as_const(taken)), decltype(taken)>);
  }

  // A range that isn't a constant_range even if it is const
  {
    ShallowConst shallow{values, values + 3};
    using Expected = std::ranges::as_const_view<std::ranges::ref_view<ShallowConst>>;
    static_assert(std::same_as<decltype(std::views::as_const(shallow)), Expected>);
    static_assert(std::same_as<decltype(std::views::as_const(std::views::all(shallow))), Expected>);
    static_assert(std::same_as<std::ranges::range_reference_t<Expected>, const int&>);
    assert(std::ranges::equal(std::views::as_const(shallow), values));
  }

  return true;
}

int main(int, char**) {
  test();
  static_assert(test());
  return 0;
}
