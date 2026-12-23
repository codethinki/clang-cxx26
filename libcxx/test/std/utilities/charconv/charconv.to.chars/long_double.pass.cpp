//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14
// XFAIL: availability-fp_to_chars-missing

// <charconv>

// to_chars_result to_chars(char* first, char* last, long double value);
// to_chars_result to_chars(char* first, char* last, long double value, chars_format fmt);
// to_chars_result to_chars(char* first, char* last, long double value, chars_format fmt, int precision);

// A long double with the value of a double that both can represent exactly in few digits has the same output.

#include <cassert>
#include <charconv>
#include <limits>
#include <string>
#include <system_error>

#include "test_macros.h"

template <class T, class... Args>
std::string str(T value, Args... args) {
  char buffer[128];
  std::to_chars_result r = std::to_chars(buffer, buffer + sizeof(buffer), value, args...);
  assert(r.ec == std::errc{});
  return std::string(buffer, r.ptr);
}

void test(double value, const char* plain, const char* scientific, const char* hex) {
  for (int sign : {1, -1}) {
    const std::string minus = sign < 0 ? "-" : "";
    long double v           = sign * static_cast<long double>(value);
    assert(str(v) == minus + plain);
    assert(str(v, std::chars_format::scientific) == minus + scientific);
    assert(str(v, std::chars_format::hex) == minus + hex);
    assert(str(sign * value, std::chars_format::hex) == minus + hex);
    for (std::chars_format fmt :
         {std::chars_format::general, std::chars_format::fixed, std::chars_format::scientific, std::chars_format::hex})
      for (int precision : {0, 1, 5, 20})
        assert(str(v, fmt, precision) == str(sign * value, fmt, precision));
  }
}

int main(int, char**) {
  test(1.0, "1", "1e+00", "1p+0");
  test(1.5, "1.5", "1.5e+00", "1.8p+0");
  test(0.0625, "0.0625", "6.25e-02", "1p-4");
  test(1234.5, "1234.5", "1.2345e+03", "1.34ap+10");

  char buffer[4];
  std::to_chars_result r = std::to_chars(buffer, buffer + sizeof(buffer), 1.0625L);
  assert(r.ec == std::errc::value_too_large && r.ptr == buffer + sizeof(buffer));

  assert(str(std::numeric_limits<long double>::infinity()) == "inf");
  assert(str(-std::numeric_limits<long double>::infinity(), std::chars_format::hex) == "-inf");

  return 0;
}
