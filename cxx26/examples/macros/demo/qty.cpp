// qty!: physical quantities with units, checked and converted at compile time.
#include <cstdio>
#include <type_traits>

#include "qty.h"

int main() {
  constexpr auto g = qty!(9.81 m/s^2);
  constexpr auto trip = qty!(3 km + 200 m);
  constexpr auto lap = qty!(1 h + 30 min);
  constexpr auto push = qty!(2 kg*m/s^2 - 500 g*m/s^2);

  // The type carries the dimension: metres per second squared, and a force.
  static_assert(std::is_same_v<std::remove_cv_t<decltype(g)>, units::quantity<units::dim<1, 0, -2>>>);
  static_assert(std::is_same_v<std::remove_cv_t<decltype(push)>, decltype(qty!(1 N))>);

  std::printf("g = %g m/s^2\n", g.value);
  std::printf("trip = %g m\n", trip.value);
  std::printf("lap = %g s\n", lap.value);
  std::printf("push = %g N\n", push.value);
  // Quantities combine: distance over time is a speed.
  auto speed = trip / lap;
  std::printf("speed = %g m/s\n", speed.value);
  return speed.value > 0.5 && speed.value < 0.6 ? 0 : 1;
}
