//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// REQUIRES: std-at-least-c++26

// <simd>

// The implementation treats widths differently: a power of two can use the vectors of the compiler, and a mask with 8
// or more of these elements converts to bits at once. Compare every kind of width with the result for each element.

#include <array>
#include <cassert>
#include <concepts>
#include <cstddef>
#include <limits>
#include <simd>
#include <span>
#include <vector>

namespace simd = std::simd;

template <class T, int N>
constexpr void test_mask(const std::array<bool, N>& expected, const typename simd::vec<T, N>::mask_type& m) {
  unsigned long long bits = 0;
  int count = 0, first = -1, last = -1;
  for (int i = 0; i != N; ++i) {
    assert(m[i] == expected[i]);
    if (!expected[i])
      continue;
    bits |= 1ULL << i;
    ++count;
    if (first < 0)
      first = i;
    last = i;
  }
  assert(m.to_ullong() == bits);
  assert(simd::all_of(m) == (count == N));
  assert(simd::any_of(m) == (count != 0));
  assert(simd::none_of(m) == (count == 0));
  assert(simd::reduce_count(m) == count);
  if (count != 0) {
    assert(simd::reduce_min_index(m) == first);
    assert(simd::reduce_max_index(m) == last);
  }
}

template <class T, int N>
constexpr void test_values(const std::array<T, N>& a, const std::array<T, N>& b) {
  using V = simd::vec<T, N>;
  V x     = simd::unchecked_load<V>(a);
  V y     = simd::unchecked_load<V>(b.begin(), b.end());
  for (int i = 0; i != N; ++i)
    assert((x[i] == a[i] || a[i] != a[i]) && (y[i] == b[i] || b[i] != b[i]));

  std::array<bool, N> r{};
  auto check = [&](auto op) {
    for (int i = 0; i != N; ++i)
      r[i] = op(a[i], b[i]);
    test_mask<T, N>(r, op(x, y));
  };
  check([](const auto& l, const auto& r) { return l == r; });
  check([](const auto& l, const auto& r) { return l != r; });
  check([](const auto& l, const auto& r) { return l < r; });
  check([](const auto& l, const auto& r) { return l > r; });
  check([](const auto& l, const auto& r) { return l <= r; });
  check([](const auto& l, const auto& r) { return l >= r; });
}

template <class T, int N>
constexpr void test() {
  using V = simd::vec<T, N>;

  // broadcast
  V seven(T(7));
  for (int i = 0; i != N; ++i)
    assert(seven[i] == T(7));
  std::array<bool, N> all{}, none{};
  all.fill(true);
  test_mask<T, N>(all, typename V::mask_type(true));
  test_mask<T, N>(none, typename V::mask_type(false));

  // comparisons; the values include both ends of the range, where the signedness matters
  std::array<T, N> a{}, b{};
  for (int i = 0; i != N; ++i) {
    a[i] = i % 5 == 0 ? std::numeric_limits<T>::lowest() : i % 5 == 1 ? std::numeric_limits<T>::max() : T(i);
    b[i] = i % 3 == 0 ? a[i] : T(N - i);
  }
  test_values<T, N>(a, b);
  test_values<T, N>(b, a);
  test_values<T, N>(a, a);
  if constexpr (std::floating_point<T>) {
    a[N / 2] = std::numeric_limits<T>::quiet_NaN();
    a[0]     = T(-0.0);
    b[0]     = T(0.0);
    test_values<T, N>(a, b);
    test_values<T, N>(a, a);
  }

  // partial loads, with fewer and with more elements than the vector has
  std::vector<T> data(N + 2);
  for (int i = 0; i != N + 2; ++i)
    data[i] = T(i + 1);
  for (int n : {0, 1, N - 1, N, N + 2}) {
    V v = simd::partial_load<V>(std::span<const T>(data.data(), n));
    V w = simd::partial_load<V>(data.begin(), n);
    for (int i = 0; i != N; ++i) {
      T expected = i < n ? T(i + 1) : T();
      assert(v[i] == expected);
      assert(w[i] == expected);
    }
  }

  // a load that converts
  std::array<signed char, N> small{};
  for (int i = 0; i != N; ++i)
    small[i] = static_cast<signed char>(i);
  V converted = simd::unchecked_load<V>(small, simd::flag_convert);
  for (int i = 0; i != N; ++i)
    assert(converted[i] == T(i));
}

template <class T>
constexpr bool test_type() {
  test<T, 1>();
  test<T, 2>();
  test<T, 3>();
  test<T, 4>();
  test<T, 7>();
  test<T, 8>();
  test<T, 12>();
  test<T, 16>();
  test<T, 32>();
  test<T, 63>();
  test<T, 64>();
  return true;
}

int main(int, char**) {
  test_type<char>();
  test_type<signed char>();
  test_type<unsigned char>();
  test_type<short>();
  test_type<int>();
  test_type<unsigned long long>();
  test_type<char16_t>();
  test_type<float>();
  test_type<double>();

  static_assert(test_type<char>());
  static_assert(test_type<int>());
  static_assert(test_type<double>());

  return 0;
}
