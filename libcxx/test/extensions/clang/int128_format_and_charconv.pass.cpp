//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// std::format, std::to_chars and std::from_chars accept __int128 on every
// platform that has the type, on Windows too.

// UNSUPPORTED: c++03, c++11, c++14, c++17
// REQUIRES: target={{(x86_64|aarch64)-.+}}

#include <cassert>
#include <charconv>
#include <format>
#include <limits>
#include <string_view>
#include <system_error>

typedef __int128 Int;
typedef unsigned __int128 UInt;

static_assert(_LIBCPP_HAS_INT128);

constexpr Int min   = std::numeric_limits<Int>::min();
constexpr Int max   = std::numeric_limits<Int>::max();
constexpr UInt umax = std::numeric_limits<UInt>::max();

template <class T>
void check_round_trip(T value) {
  for (int base = 2; base <= 36; ++base) {
    char buffer[129]; // the sign and 128 digits
    const std::to_chars_result written = std::to_chars(buffer, buffer + sizeof(buffer), value, base);
    assert(written.ec == std::errc());

    T read                              = 42;
    const std::from_chars_result parsed = std::from_chars(buffer, written.ptr, read, base);
    assert(parsed.ec == std::errc());
    assert(parsed.ptr == written.ptr);
    assert(read == value);
  }
}

template <class T>
void check_out_of_range(std::string_view text) {
  T value                             = 42;
  const std::from_chars_result parsed = std::from_chars(text.data(), text.data() + text.size(), value);
  assert(parsed.ec == std::errc::result_out_of_range);
  assert(parsed.ptr == text.data() + text.size());
  assert(value == 42);
}

int main(int, char**) {
  for (Int value : {Int(0), Int(1), Int(-1), Int(1) << 64, -(Int(1) << 100), min, max})
    check_round_trip(value);
  for (UInt value : {UInt(0), UInt(1), UInt(1) << 64, umax})
    check_round_trip(value);

  check_out_of_range<Int>("170141183460469231731687303715884105728");
  check_out_of_range<Int>("-170141183460469231731687303715884105729");
  check_out_of_range<UInt>("340282366920938463463374607431768211456");

  assert(std::format("{}", min) == "-170141183460469231731687303715884105728");
  assert(std::format("{}", max) == "170141183460469231731687303715884105727");
  assert(std::format("{}", umax) == "340282366920938463463374607431768211455");
  assert(std::format("{:#x}", umax) == "0xffffffffffffffffffffffffffffffff");
  assert(std::format("{:>+8}|{:08b}", Int(42), UInt(5)) == "     +42|00000101");
  assert(std::format(L"{}", min) == L"-170141183460469231731687303715884105728");
  return 0;
}
