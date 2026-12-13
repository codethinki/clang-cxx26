// sql!: a SELECT written as tokens becomes a typed query over the structs of a
// namespace; a misspelled table or column is a located error with a fix.
#include <cstdio>
#include <string>
#include <tuple>
#include <type_traits>
#include <vector>

#include "sql.h"

namespace shop {
struct users {
  std::string name;
  int age;
  std::string email;
};
struct orders {
  int id;
  std::string user;
  double total;
};
} // namespace shop

int main() {
  const std::vector<shop::users> users{{"root", 40, "r@x"}, {"ann", 30, "a@x"}, {"bob", 17, "b@x"}};
  const std::vector<shop::orders> orders{{1, "ann", 9.5}, {2, "bob", 30.25}, {3, "cy", 12.0}};
  const int min_age = 18;

  // The type of the query knows its row: a tuple of the selected members.
  auto adults = sql!<^^shop>(SELECT u.name, u.age FROM users AS u WHERE u.age > {min_age} AND u.name <> "root");
  static_assert(std::is_same_v<decltype(adults)::row, std::tuple<std::string, int>>);
  std::printf("%s\n", adults.to_string().c_str());
  for (const auto& [name, age] : adults.run(users))
    std::printf("  %s is %d\n", name.c_str(), age);

  // `*` selects every member; ORDER BY sorts.
  auto biggest = sql!<^^shop>(SELECT * FROM orders ORDER BY total DESC);
  std::printf("%s\n", biggest.to_string().c_str());
  const auto sorted = biggest.run(orders);
  for (const auto& [id, user, total] : sorted)
    std::printf("  order %d by %s: %.2f\n", id, user.c_str(), total);

  return adults.run(users).size() == 1 && std::get<0>(sorted.front()) == 2 ? 0 : 1;
}
