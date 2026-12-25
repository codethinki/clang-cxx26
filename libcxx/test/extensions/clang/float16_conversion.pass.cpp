//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// Without F16C Clang calls functions of compiler-rt (or libgcc) for these
// conversions. On Windows the object file has to name the library.

// UNSUPPORTED: c++03
// REQUIRES: target={{(x86_64|aarch64)-.+}}

#include <cassert>

// The optimizer must not know the operands.
template <class T>
T hide(T value) {
  volatile T hidden = value;
  return hidden;
}

int main(int, char**) {
  assert(static_cast<_Float16>(hide(1.5f)) == static_cast<_Float16>(1.5));
  assert(static_cast<_Float16>(hide(-0x1p-24)) == static_cast<_Float16>(-0x1p-24));
  assert(static_cast<float>(hide(static_cast<_Float16>(65504))) == 65504.0f);
  assert(static_cast<double>(hide(static_cast<_Float16>(-0.25))) == -0.25);
  assert(hide(static_cast<_Float16>(1.5)) * hide(static_cast<_Float16>(-3)) == static_cast<_Float16>(-4.5));
  return 0;
}
