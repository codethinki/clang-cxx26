// tr!: a message key looked up in a catalog while the program compiles.
#include <cstdio>
#include <string>

#include "tr.h"

inline constexpr i18n::catalog messages = {
    {"greeting.hello", "Hello, {name}!"},
    {"cart.items", "{count} items in your cart"},
    {"cart.empty", "Your cart is empty"},
    {"cart.twice", "{n} and {n}"},
};

int main() {
  // The key is checked against the catalog (a typo is a compile error with a
  // fix-it), and its {name} placeholders are filled from named arguments.
  const std::string hello = tr!<messages>(greeting.hello, name = std::string("Ann"));
  const std::string items = tr!<messages>(cart.items, count = 3);
  const std::string empty = tr!<messages>(cart.empty);
  std::puts(hello.c_str());
  std::puts(items.c_str());
  std::puts(empty.c_str());

  // A placeholder used twice reuses one argument, evaluated once.
  int counter = 0;
  const std::string twice = tr!<messages>(cart.twice, n = counter++);
  std::puts(twice.c_str());

  return hello == "Hello, Ann!" && items == "3 items in your cart" && empty == "Your cart is empty" &&
                 twice == "0 and 0" && counter == 1
             ? 0
             : 1;
}
