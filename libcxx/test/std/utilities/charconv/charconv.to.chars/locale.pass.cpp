//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14
// UNSUPPORTED: no-localization
// XFAIL: availability-fp_to_chars-missing
// XFAIL: availability-fp_from_chars-missing
// REQUIRES: locale.fr_FR.UTF-8

// <charconv>

// [charconv.to.chars], [charconv.from.chars]: the conversions do not depend on the locale. The decimal separator of
// this one is a comma.

#include <cassert>
#include <charconv>
#include <clocale>
#include <string>
#include <system_error>

#include "platform_support.h"
#include "test_macros.h"

template <class T>
void test() {
  for (std::chars_format fmt :
       {std::chars_format::general, std::chars_format::fixed, std::chars_format::scientific, std::chars_format::hex}) {
    char buffer[128];
    std::to_chars_result r = std::to_chars(buffer, buffer + sizeof(buffer), T(1.5), fmt);
    assert(r.ec == std::errc{});
    std::string out(buffer, r.ptr);
    assert(out.substr(0, 2) == "1." && out.find(',') == std::string::npos);

    T value                  = 0;
    std::from_chars_result f = std::from_chars(buffer, r.ptr, value, fmt);
    assert(f.ec == std::errc{} && f.ptr == r.ptr && value == T(1.5));

    r = std::to_chars(buffer, buffer + sizeof(buffer), T(1.5), fmt, 3);
    assert(r.ec == std::errc{});
    out.assign(buffer, r.ptr);
    assert(out.substr(0, 2) == "1." && out.find(',') == std::string::npos);
  }
  char buffer[128];
  std::to_chars_result r = std::to_chars(buffer, buffer + sizeof(buffer), T(1.5));
  assert(r.ec == std::errc{} && std::string(buffer, r.ptr) == "1.5");
}

int main(int, char**) {
  assert(std::setlocale(LC_ALL, LOCALE_fr_FR_UTF_8) != nullptr);
  test<double>();
  test<long double>();

  return 0;
}
