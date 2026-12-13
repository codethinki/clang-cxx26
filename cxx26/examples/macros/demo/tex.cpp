// tex!: formulas written in TeX, as double expressions; the parts without
// variables are computed at compile time.
#include <cmath>
#include <cstdio>
#include <numbers>
#include <type_traits>

#include "tex.h"

// The golden ratio is one literal: no call and no operator is left.
constexpr double golden = tex!(\frac{1 + \sqrt{5}}{2});
static_assert(golden == (1 + std::sqrt(5.0)) / 2);
// The volume of the unit sphere: (4/3) pi r^3, with r = 1 folded in.
constexpr double sphere = tex!(\frac{4}{3} \pi \cdot 1^3);
static_assert(sphere == 4.0 / 3.0 * std::numbers::pi * 1);

// The roots of a x^2 + b x + c: the letters are the parameters.
double larger_root(double a, double b, double c) { return tex!(\frac{-b + \sqrt{b^2 - 4ac}}{2a}); }
double smaller_root(double a, double b, double c) { return tex!(\frac{-b - \sqrt{b^2 - 4ac}}{2a}); }

// Subscripts index an array; Greek letters are variables of that name.
double lerp_step(const double (&x)[3], int i, double alpha) { return tex!(x_i + \alpha (x_{i+1} - x_i)); }

int main() {
  static_assert(std::is_same_v<decltype(tex!(2 \pi)), double>);
  std::printf("golden ratio  = %.12f\n", golden);
  std::printf("unit sphere   = %.12f\n", sphere);
  std::printf("roots of x^2 - 3x + 2: %g and %g\n", larger_root(1, -3, 2), smaller_root(1, -3, 2));
  const double x[3] = {1, 2, 4};
  std::printf("halfway from x[1] to x[2] = %g\n", lerp_step(x, 1, 0.5));
  return larger_root(1, -3, 2) == 2.0 && smaller_root(1, -3, 2) == 1.0 && lerp_step(x, 1, 0.5) == 3.0 ? 0 : 1;
}
