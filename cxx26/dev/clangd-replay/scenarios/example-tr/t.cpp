#include <tr.h>
#include <string>
inline constexpr i18n::catalog messages = {{"greeting.hello", "Hello, {name}!"}, {"cart.items", "{count} items in your cart"}, {"cart.empty", "Your cart is empty"}};
auto ok = tr!<messages>(greeting.hello, name = std::string("Ann"));
auto missing = tr!<messages>(greeting.hello);
auto in_cart = tr!<messages>(cart.);
auto in_first = tr!<messages>();
int counter = 0;
auto in_arg = tr!<messages>(cart.items, count = cou);
#define ID(x) (x)
auto wrapped = ID(tr!<messages>(cart.items, count = 1));
