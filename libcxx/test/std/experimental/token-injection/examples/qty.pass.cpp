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
// RUN: %{exec} %t.exe

// qty!: a physical quantity such as 9.81 m/s^2 evaluates to a typed
// units::quantity whose value the macro computes in SI
// (cxx26/examples/macros/include/qty.h).

#include <cstdio>
#include <type_traits>

#include "qty.h"

// ---------------------------------------------------- the produced types ----

static_assert(std::is_same_v<decltype(qty!(9.81 m/s^2)), units::quantity<units::dim<1, 0, -2>>>);
static_assert(std::is_same_v<decltype(qty!(1 N)), units::quantity<units::dim<1, 1, -2>>>);
static_assert(std::is_same_v<decltype(qty!(2 Hz)), units::quantity<units::dim<0, 0, -1>>>);
static_assert(std::is_same_v<decltype(qty!(3)), units::quantity<units::dim<0, 0, 0>>>);
static_assert(std::is_same_v<decltype(qty!(3 km + 200 m)), units::quantity<units::dim<1, 0, 0>>>);
static_assert(std::is_same_v<decltype(qty!(5 kg*m/s^2)), units::quantity<units::dim<1, 1, -2>>>);
static_assert(std::is_same_v<decltype(qty!(4 m^2)), units::quantity<units::dim<2, 0, 0>>>);
static_assert(std::is_same_v<decltype(qty!(4 m m m)), units::quantity<units::dim<3, 0, 0>>>);
static_assert(std::is_same_v<decltype(qty!(4 s^-1)), units::quantity<units::dim<0, 0, -1>>>);
static_assert(std::is_same_v<decltype(qty!(4 m/s/s)), units::quantity<units::dim<1, 0, -2>>>);

// ----------------------------------------------------------- the values ----

// A quantity macro is a constant expression.
static_assert(qty!(9.81 m/s^2).value == 9.81);
static_assert(qty!(3 km + 200 m).value == 3200.0);
static_assert(qty!(90 min).value == 5400.0);
static_assert(qty!(5 g).value == 0.005);
static_assert(qty!(2 Hz).value == 2.0);
static_assert(qty!(3).value == 3.0);
static_assert(qty!(1 h - 30 min).value == 1800.0);
static_assert(qty!(36 km/h).value == 10.0);
static_assert(qty!(2 m*s).value == 2.0);
static_assert(qty!(2 kg m/s^2).value == 2.0);
static_assert(qty!(1.5e3 mm).value == 1.5);
static_assert(qty!(1 m - 3 m).value == -2.0);
static_assert(qty!(2 s^-1).value == 2.0);

// The value is the quantity: the macro's result works with the operators.
static_assert((qty!(3 m) + qty!(2 km)).value == 2003.0);
static_assert((qty!(6 m) / qty!(2 s)).value == 3.0);
static_assert(std::is_same_v<decltype(qty!(6 m) / qty!(2 s)), decltype(qty!(3 m/s))>);
static_assert(std::is_same_v<decltype(qty!(2 kg) * qty!(3 m/s^2)), decltype(qty!(1 N))>);

// The units are found by reflection: every unit object of namespace units.
static_assert(units::km.scale == 1000.0);
static_assert(units::N.M == 1);

int failures = 0;
void check(bool ok, const char* what) {
  if (!ok) {
    std::fprintf(stderr, "FAILED: %s\n", what);
    ++failures;
  }
}
#define CHECK(c) check((c), #c)

int main(int, char**) {
  CHECK(qty!(9.81 m/s^2).value == 9.81);
  CHECK(qty!(3 km + 200 m).value == 3200.0);
  CHECK(qty!(90 min).value == 5400.0);
  CHECK(qty!(5 g).value == 0.005);
  CHECK(qty!(2 Hz).value == 2.0);
  CHECK(qty!(3).value == 3.0);

  // Inside a larger expression, and with a run-time operand.
  double x = 4.0;
  CHECK((x * qty!(2 m).value) == 8.0);
  auto speed = qty!(100 km) / qty!(2 h);
  CHECK(speed.value > 13.88 && speed.value < 13.89);
  // Inside a preprocessor macro's argument too.
  CHECK(qty!(2 Hz).value == 2.0);
  return failures;
}
