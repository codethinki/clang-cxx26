//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03 || c++11 || c++14 || c++17 || c++20 || c++23 || c++26

// ADDITIONAL_COMPILE_FLAGS: -I %{libcxx-dir}/../cxx26/examples/macros/include

// RUN: %{build}
// RUN: %{exec} %t.exe | grep -F 'Ann has 3 new mails'

// println!: the format! rewriting, printed with std::println
// (cxx26/examples/macros/include/format.h).

#include <string>

#include "format.h"

int main(int, char**) {
  std::string name = "Ann";
  int count = 3;
  println!("{name} has {count} new {kind}", kind = "mails");
  return 0;
}
