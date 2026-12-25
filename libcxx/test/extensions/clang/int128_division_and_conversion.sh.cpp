//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// Clang calls functions of compiler-rt (or libgcc) for these operations. On
// Windows the object file has to name the library, no option asks for it here.
// .ci/fork/release/build-windows.ps1 runs this file with a new install too.
//
// Two steps, as build systems do it: with the -nostdlib of the link flags in the
// same command Clang would not name the library.

// UNSUPPORTED: c++03
// REQUIRES: target={{(x86_64|aarch64)-.+}}

// RUN: %{cxx} %{flags} %{compile_flags} -c %s -o %t.o
// RUN: %{cxx} %{flags} %t.o %{link_flags} -o %t.exe
// RUN: %{exec} %t.exe

#include <cassert>
#include <cstddef>

typedef __int128 Int;
typedef unsigned __int128 UInt;

constexpr UInt make(unsigned long long high, unsigned long long low) { return static_cast<UInt>(high) << 64 | low; }

// The optimizer must not know the operands.
template <class T>
T hide(T value) {
  volatile T hidden = value;
  return hidden;
}

template <class T>
void check_division(T a, T b, T quotient, T remainder) {
  assert(hide(a) / hide(b) == quotient);
  assert(hide(a) % hide(b) == remainder);
}

template <class Float>
void check_conversion(Int integer, Float number) {
  assert(static_cast<Float>(hide(integer)) == number);
  assert(static_cast<Int>(hide(number)) == integer);
  assert(static_cast<Float>(hide(-integer)) == -number);
  assert(static_cast<Int>(hide(-number)) == -integer);
}

template <class Float>
void check_unsigned_conversion(UInt integer, Float number) {
  assert(static_cast<Float>(hide(integer)) == number);
  assert(static_cast<UInt>(hide(number)) == integer);
}

void test_division() {
  // 10^30 / 7, with all signs.
  const Int a = static_cast<Int>(1000000000000000ll) * 1000000000000000ll;
  const Int q = static_cast<Int>(make(0x1cd98a8b0ull, 0xa10b44609249249ull));
  const Int r = 1;
  check_division<Int>(a, 7, q, r);
  check_division<Int>(-a, 7, -q, -r);
  check_division<Int>(a, -7, -q, r);
  check_division<Int>(-a, -7, q, -r);

  const Int min = static_cast<Int>(static_cast<UInt>(1) << 127);
  const Int max = static_cast<Int>(~static_cast<UInt>(0) >> 1);
  check_division<Int>(min, 1, min, 0);
  check_division<Int>(min, max, -1, -1);
  check_division<Int>(max, min, 0, max);
  check_division<Int>(0, min, 0, 0);
  check_division<Int>(-1, 2, 0, -1);

  check_division<UInt>(~static_cast<UInt>(0), 10, make(0x1999999999999999ull, 0x9999999999999999ull), 5);
  check_division<UInt>(~static_cast<UInt>(0), make(1, 0), ~0ull, ~0ull);
  check_division<UInt>(make(1, 0), make(1, 1), 0, make(1, 0));

  // The result has to fit together for operands of all sizes.
  const UInt values[] = {
      1, 3, 0xffffffffu, 0x100000001ull, ~0ull, make(1, 0), make(3, 5), make(0x123456789abcdefull, 42), ~make(0, 0)};
  for (std::size_t i = 0; i != sizeof(values) / sizeof(*values); ++i) {
    for (std::size_t j = 0; j != sizeof(values) / sizeof(*values); ++j) {
      const UInt x = hide(values[i]), y = hide(values[j]);
      assert(x / y * y + x % y == x);
      assert(x % y < y);

      const Int sx = static_cast<Int>(x), sy = static_cast<Int>(y);
      const Int remainder = sx % sy;
      assert(sx / sy * sy + remainder == sx);
      assert(remainder == 0 || (remainder < 0) == (sx < 0));
      assert((remainder < 0 ? -remainder : remainder) < (sy < 0 ? -sy : sy) || sy == min);
    }
  }
}

void test_conversion() {
  check_conversion<double>(static_cast<Int>(1) << 100, 0x1p100);
  check_conversion<double>(static_cast<Int>(make(0x3, 0x8000000000000000ull)), 0x1.cp65);
  check_conversion<double>(12345, 12345.0);
  check_conversion<double>(0, 0.0);
  check_conversion<float>(static_cast<Int>(1) << 100, 0x1p100f);
  check_conversion<float>(static_cast<Int>(make(0x3, 0x8000000000000000ull)), 0x1.cp65f);
  check_conversion<float>(12345, 12345.0f);

  check_unsigned_conversion<double>(static_cast<UInt>(1) << 127, 0x1p127);
  check_unsigned_conversion<double>(make(0xfffffffffffff800ull, 0), 0x1.fffffffffffffp127);
  check_unsigned_conversion<float>(static_cast<UInt>(1) << 127, 0x1p127f);
  check_unsigned_conversion<float>(make(0xffffff0000000000ull, 0), 0x1.fffffep127f);

  // Rounds to the nearest number, to the even one in the middle.
  assert(static_cast<double>(hide(make(1, 1))) == 0x1p64);
  assert(static_cast<double>(hide(make(1, 0x800))) == 0x1p64);
  assert(static_cast<double>(hide(make(1, 0x801))) == 0x1.0000000000001p64);
  assert(static_cast<float>(hide(~static_cast<UInt>(0) >> 1)) == 0x1p127f);

  // The other direction cuts off.
  assert(static_cast<Int>(hide(-1.75)) == -1);
  assert(static_cast<Int>(hide(1.75f)) == 1);
  assert(static_cast<UInt>(hide(0.5)) == 0);
}

int main(int, char**) {
  test_division();
  test_conversion();
  return 0;
}
