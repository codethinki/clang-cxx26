//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17, c++20

// The iterators of a borrowed range have to stay valid after the end of its lifetime. Many views are borrowed ranges if
// their underlying view is one, so their iterators must not refer to the view. In a constant expression every read
// through a dangling pointer is an error, so this test can't pass by accident.

#include <cassert>
#include <cstddef>
#include <iterator>
#include <ranges>
#include <span>
#include <tuple>
#include <utility>

#include "test_iterators.h"
#include "test_macros.h"

// Returns the number of elements.
template <class MakeView>
constexpr std::ptrdiff_t test_dead_view(MakeView make_view) {
  using View = decltype(make_view());
  static_assert(std::ranges::borrowed_range<View>);

  // The view is destroyed at the end of each lambda.
  auto first = [&] {
    auto view = make_view();
    return std::ranges::begin(view);
  };
  auto last = [&] {
    auto view = make_view();
    return std::ranges::end(view);
  }();

  std::ptrdiff_t size = 0;
  auto it             = first();
  for (; it != last; ++it) {
    (void)*it;
    ++size;
  }

  if constexpr (std::ranges::bidirectional_range<View>) {
    auto back = it;
    for (std::ptrdiff_t i = 0; i != size; ++i) {
      --back;
      (void)*back;
    }
    assert(back == first());
  }

  if constexpr (std::ranges::random_access_range<View>) {
    auto random = first();
    (void)random[size - 1];
    random += size;
    assert(random == it);
    random -= size;
    assert(random == first());
    assert(first() < it);
  }

  if constexpr (std::sized_sentinel_for<decltype(last), decltype(it)>) {
    assert(last - first() == size);
    assert(last - it == 0);
    assert(first() - last == -size);
  }

  if constexpr (std::sized_sentinel_for<std::default_sentinel_t, decltype(it)>) {
    assert(std::default_sentinel - first() == size);
    assert(std::default_sentinel - it == 0);
  }

  return size;
}

template <class Adaptor>
constexpr void test_adaptor(Adaptor adaptor, std::ptrdiff_t expected) {
  int a[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};

  auto test_range = [&]<class Iter, class Sent>(Iter first, Sent last) {
    assert(test_dead_view([=] { return adaptor(std::ranges::subrange(first, last)); }) == expected);
  };

  assert(test_dead_view([&] { return adaptor(std::span(a)); }) == expected);
  assert(test_dead_view([&] { return adaptor(std::span<const int>(a)); }) == expected);

  using Random  = random_access_iterator<int*>;
  using Bidi    = bidirectional_iterator<int*>;
  using Forward = forward_iterator<int*>;
  test_range(Random(a), Random(a + 10));
  test_range(Random(a), sentinel_wrapper(Random(a + 10)));
  test_range(Random(a), sized_sentinel(Random(a + 10)));
  test_range(Bidi(a), Bidi(a + 10));
  test_range(Bidi(a), sentinel_wrapper(Bidi(a + 10)));
  test_range(Bidi(a), sized_sentinel(Bidi(a + 10)));
  test_range(Forward(a), Forward(a + 10));
  test_range(Forward(a), sentinel_wrapper(Forward(a + 10)));
  test_range(Forward(a), sized_sentinel(Forward(a + 10)));
}

// For the adaptors that also are borrowed ranges if the underlying view is an input range.
template <class Adaptor>
constexpr void test_input_adaptor(Adaptor adaptor, std::ptrdiff_t expected) {
  test_adaptor(adaptor, expected);

  int a[]     = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
  using Input = cpp20_input_iterator<int*>;
  assert(test_dead_view([&] { return adaptor(std::ranges::subrange(Input(a), sentinel_wrapper(Input(a + 10)))); }) ==
         expected);
  assert(test_dead_view([&] { return adaptor(std::ranges::subrange(Input(a), sized_sentinel(Input(a + 10)))); }) ==
         expected);
}

constexpr bool test() {
  namespace views = std::views;

  test_input_adaptor([](auto v) { return views::stride(std::move(v), 1); }, 10);
  test_input_adaptor([](auto v) { return views::stride(std::move(v), 3); }, 4);
  test_input_adaptor([](auto v) { return views::stride(std::move(v), 5); }, 2);
  test_input_adaptor([](auto v) { return views::stride(std::move(v), 20); }, 1);
  test_input_adaptor([](auto v) { return std::ranges::as_const_view(std::move(v)); }, 10);
  test_input_adaptor([](auto v) { return views::as_rvalue(std::move(v)); }, 10);
  test_input_adaptor([](auto v) { return views::drop(std::move(v), 3); }, 7);
  test_input_adaptor([](auto v) { return views::drop_while(std::move(v), [](int i) { return i < 4; }); }, 6);
  test_input_adaptor([](auto v) { return views::enumerate(std::move(v)); }, 10);
  test_input_adaptor([](auto v) { return views::elements<1>(views::enumerate(std::move(v))); }, 10);
  test_input_adaptor([](auto v) { return views::take(std::move(v), 4); }, 4);
  test_input_adaptor([](auto v) { return views::zip(std::move(v), views::iota(0, 10)); }, 10);

  test_adaptor([](auto v) { return views::adjacent<3>(std::move(v)); }, 8);
  test_adaptor([](auto v) { return views::chunk(std::move(v), 3); }, 4);
  test_adaptor([](auto v) { return views::common(std::move(v)); }, 10);
  test_adaptor([](auto v) { return views::slide(std::move(v), 3); }, 8);

  // Adaptors on top of each other
  test_adaptor([](auto v) { return views::stride(views::stride(std::move(v), 2), 2); }, 3);
  test_adaptor([](auto v) { return views::stride(views::chunk(std::move(v), 2), 2); }, 3);
  test_adaptor([](auto v) { return views::chunk(views::stride(std::move(v), 2), 2); }, 3);
  test_adaptor([](auto v) { return views::slide(views::stride(std::move(v), 2), 2); }, 4);

  {
    int a[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
    assert(test_dead_view([&] { return views::reverse(std::span(a)); }) == 10);
    assert(test_dead_view([&] { return views::reverse(views::stride(std::span(a), 3)); }) == 4);
#if TEST_STD_VER >= 26
    assert(test_dead_view([&] { return views::as_input(std::span(a)); }) == 10);
#endif
  }

  return true;
}

int main(int, char**) {
  test();
  static_assert(test());

  return 0;
}
