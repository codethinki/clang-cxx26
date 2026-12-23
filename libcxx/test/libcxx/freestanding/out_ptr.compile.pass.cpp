// -*- C++ -*-
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// UNSUPPORTED: c++03, c++11, c++14, c++17, c++20
// ADDITIONAL_COMPILE_FLAGS: -ffreestanding -fno-exceptions -D_LIBCPP_HAS_NO_THREADS

#include <memory>

#include "test_macros.h"

int main(int, char**) {
  int* raw = nullptr;
  std::unique_ptr<int> ptr;
  {
    auto out_handle                 = std::out_ptr(ptr);
    *static_cast<int**>(out_handle) = raw;
  }
  {
    auto inout_handle                 = std::inout_ptr(ptr);
    *static_cast<int**>(inout_handle) = raw;
  }
  return 0;
}
