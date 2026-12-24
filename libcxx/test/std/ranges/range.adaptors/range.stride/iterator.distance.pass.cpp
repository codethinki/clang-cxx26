//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17, c++20

// friend constexpr difference_type operator-(const iterator& x, const iterator& y)
//   requires sized_sentinel_for<iterator_t<Base>, iterator_t<Base>>;
// friend constexpr difference_type operator-(default_sentinel_t y, const iterator& x)
//   requires sized_sentinel_for<sentinel_t<Base>, iterator_t<Base>>;
// friend constexpr difference_type operator-(const iterator& x, default_sentinel_t y)
//   requires sized_sentinel_for<sentinel_t<Base>, iterator_t<Base>>;

#include <cassert>
#include <concepts>
#include <cstddef>
#include <iterator>
#include <ranges>
#include <utility>

#include "test_iterators.h"

// An input iterator that is its own sized sentinel
struct SizedInputIter {
  using iterator_concept = std::input_iterator_tag;
  using value_type       = int;
  using difference_type  = std::ptrdiff_t;

  int* ptr = nullptr;

  constexpr int& operator*() const { return *ptr; }
  constexpr SizedInputIter& operator++() {
    ++ptr;
    return *this;
  }
  constexpr void operator++(int) { ++ptr; }
  friend constexpr bool operator==(SizedInputIter, SizedInputIter) = default;
  friend constexpr std::ptrdiff_t operator-(SizedInputIter x, SizedInputIter y) { return x.ptr - y.ptr; }
};
static_assert(!std::forward_iterator<SizedInputIter>);
static_assert(std::sized_sentinel_for<SizedInputIter, SizedInputIter>);

template <class Iter, class Sent>
constexpr void test_distance(std::ptrdiff_t size, std::ptrdiff_t stride) {
  int a[10]                     = {};
  auto view                     = std::views::stride(std::ranges::subrange(Iter(a), Sent(Iter(a + size))), stride);
  const std::ptrdiff_t expected = (size + stride - 1) / stride;

  auto it = view.begin();
  for (std::ptrdiff_t i = 0; i <= expected; ++i) {
    // The last increment stops at the end even if there are fewer than `stride` elements left.
    assert(std::default_sentinel - it == expected - i);
    assert(it - std::default_sentinel == i - expected);
    if constexpr (std::sized_sentinel_for<Iter, Iter>) {
      assert(it - view.begin() == i);
      assert(view.begin() - it == -i);
    }
    if constexpr (std::ranges::common_range<decltype(view)>) {
      assert(view.end() - it == expected - i);
      assert(it - view.end() == i - expected);
    }
    if (i != expected)
      ++it;
  }
  assert(it == std::default_sentinel);
}

constexpr bool test() {
  for (std::ptrdiff_t size = 0; size <= 10; ++size) {
    for (std::ptrdiff_t stride = 1; stride <= 11; ++stride) {
      test_distance<int*, int*>(size, stride);
      test_distance<random_access_iterator<int*>, random_access_iterator<int*>>(size, stride);
      test_distance<bidirectional_iterator<int*>, sized_sentinel<bidirectional_iterator<int*>>>(size, stride);
      test_distance<forward_iterator<int*>, sized_sentinel<forward_iterator<int*>>>(size, stride);
      test_distance<cpp20_input_iterator<int*>, sized_sentinel<cpp20_input_iterator<int*>>>(size, stride);
      test_distance<SizedInputIter, SizedInputIter>(size, stride);
    }
  }

  // The conversion from iterator<false> to iterator<true>
  {
    int a[]                                = {0, 1, 2, 3, 4, 5, 6};
    auto view                              = std::views::stride(std::views::transform(a, [](int i) { return i; }), 3);
    using View                             = decltype(view);
    std::ranges::iterator_t<const View> it = view.begin();
    static_assert(!std::same_as<decltype(it), std::ranges::iterator_t<View>>);
    assert(std::default_sentinel - it == 3);
    ++it;
    assert(*it == 3);
    ++it;
    assert(*it == 6);
    ++it;
    assert(it == std::default_sentinel);
    assert(it == std::as_const(view).end());
  }

  return true;
}

int main(int, char**) {
  test();
  static_assert(test());

  return 0;
}
