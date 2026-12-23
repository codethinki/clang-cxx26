#include <algorithm>
#include <format>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <ranges>
#include <set>
#include <string>
#include <unordered_set>
#include <variant>
struct Item {
  std::string name;
  int count = 0;
  auto operator<=>(Item const &) const = default;
};
template <class T> T sum(std::map<std::string, T> const &m) {
  T r{};
  for (auto const &[k, v] : m)
    r += v;
  return r;
}
constexpr int primes(int n) {
  int c = 0;
  for (int i = 2; i < n; ++i) {
    bool p = true;
    for (int j = 2; j * j <= i; ++j)
      if (i % j == 0) {
        p = false;
        break;
      }
    c += p;
  }
  return c;
}
static_assert(primes(2000) == 303);
int main() {
  std::map<std::string, int> a{{"x", 1}, {"y", 2}};
  std::map<std::string, double> b{{"z", 1.5}};
  auto items = std::make_unique<std::set<Item>>();
  items->insert({"q", 3});
  std::variant<int, std::string, Item> v = Item{"w", 4};
  std::unordered_set<std::string> u{"p"};
  auto r = std::views::iota(0, 50) |
           std::views::filter([](int i) { return i % 3; }) |
           std::views::transform([](int i) { return i * i; });
  std::visit([](auto const &x) { std::cout << sizeof(x); }, v);
  std::cout << std::format("{} {:.2f} {}\n", sum(a), sum(b),
                           *std::ranges::max_element(r));
}
