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

// sql!: a SELECT written as tokens becomes a typed query over the structs of a
// namespace, checked against their members
// (cxx26/examples/macros/include/sql.h).

#include <cstdio>
#include <string>
#include <string_view>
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

int min_age = 18;
std::string banned = "root";

int failures = 0;
void check(bool ok, const char* what) {
  if (!ok) {
    std::fprintf(stderr, "FAILED: %s\n", what);
    ++failures;
  }
}
#define CHECK(...) check((__VA_ARGS__), #__VA_ARGS__)

int main(int, char**) {
  // ------------------------------------------------------------ users ----
  auto q = sql!<^^shop>(SELECT u.name, u.age FROM users AS u WHERE u.age > {min_age} AND u.name <> "root");
  static_assert(std::is_same_v<decltype(q)::row, std::tuple<std::string, int>>);
  static_assert(std::is_same_v<
                decltype(q),
                sql_lib::select<
                    sql_lib::columns<&shop::users::name, &shop::users::age>, sql_lib::from<shop::users>,
                    sql_lib::where<sql_lib::and_<sql_lib::gt<sql_lib::col<&shop::users::age>, sql_lib::param<int>>,
                                                 sql_lib::ne<sql_lib::col<&shop::users::name>,
                                                             sql_lib::lit<std::string_view>>>>,
                    sql_lib::no_order>>);

  const std::vector<shop::users> rows{{"root", 40, "r@x"}, {"ann", 30, "a@x"}, {"bob", 17, "b@x"}};
  using row = decltype(q)::row;
  CHECK(q.run(rows) == std::vector<row>{{"ann", 30}});
  CHECK(q.to_string() == "SELECT name, age FROM users WHERE (age > ?) AND (name <> 'root')");

  // The parameter is the value `{min_age}` had when the query was built.
  min_age = 35;
  CHECK((q.run(rows) == std::vector<row>{{"ann", 30}}));
  min_age = 18;

  // ----------------------------------------------------------- orders ----
  const std::vector<shop::orders> orders{{1, "ann", 9.5}, {2, "bob", 30.25}, {3, "cy", 12.0}};
  auto all = sql!<^^shop>(SELECT * FROM orders ORDER BY total DESC);
  static_assert(std::is_same_v<decltype(all)::row, std::tuple<int, std::string, double>>);
  static_assert(std::is_same_v<
                decltype(all),
                sql_lib::select<sql_lib::columns<&shop::orders::id, &shop::orders::user, &shop::orders::total>,
                                sql_lib::from<shop::orders>, sql_lib::no_where,
                                sql_lib::order_by<&shop::orders::total, true>>>);
  const auto sorted = all.run(orders);
  CHECK(sorted.size() == 3);
  CHECK(std::get<0>(sorted[0]) == 2 && std::get<0>(sorted[1]) == 3 && std::get<0>(sorted[2]) == 1);
  // `*` is not remembered by the type: it prints the column list.
  CHECK(all.to_string() == "SELECT id, user, total FROM orders ORDER BY total DESC");

  // ASC is the other direction and keeps equal keys in their order.
  auto asc = sql!<^^shop>(SELECT id FROM orders ORDER BY total ASC);
  static_assert(std::is_same_v<decltype(asc)::row, std::tuple<int>>);
  const auto up = asc.run(orders);
  CHECK(up.size() == 3 && std::get<0>(up[0]) == 1 && std::get<0>(up[1]) == 3 && std::get<0>(up[2]) == 2);
  CHECK(asc.to_string() == "SELECT id FROM orders ORDER BY total ASC");

  // ------------------------------------------- keywords and connectives ----
  // Keywords in any case; `and`, `or` and `not` are C++ alternative tokens.
  auto lower = sql!<^^shop>(select name from users where age >= 18 and not name = {banned} or age < 5);
  CHECK(lower.run(rows) == std::vector<std::tuple<std::string>>{{"ann"}});
  CHECK(lower.to_string() ==
        "SELECT name FROM users WHERE ((age >= 18) AND NOT (name = ?)) OR (age < 5)");

  // AND binds tighter than OR, and parentheses group.
  auto grouped = sql!<^^shop>(SELECT id FROM orders WHERE (id = 1 OR id = 3) AND total <= 12.0);
  CHECK(grouped.run(orders) == std::vector<std::tuple<int>>{{1}, {3}});
  CHECK(grouped.to_string() == "SELECT id FROM orders WHERE ((id = 1) OR (id = 3)) AND (total <= 12.0)");
  auto loose = sql!<^^shop>(SELECT id FROM orders WHERE id = 1 OR id = 2 AND total > 100.0);
  CHECK(loose.run(orders) == std::vector<std::tuple<int>>{{1}});
  CHECK(loose.to_string() == "SELECT id FROM orders WHERE (id = 1) OR ((id = 2) AND (total > 100.0))");

  // Each comparison operator; a negative number; a string with a quote.
  auto ops = sql!<^^shop>(SELECT id FROM orders WHERE id <> 2 AND id > -1 AND id >= 1 AND id < 4 AND id <= 3);
  CHECK(ops.run(orders) == std::vector<std::tuple<int>>{{1}, {3}});
  auto quoted = sql!<^^shop>(SELECT name FROM users WHERE email = "it's");
  CHECK(quoted.to_string() == "SELECT name FROM users WHERE email = 'it''s'");

  // A column may be compared with another column, and the unqualified name
  // and the table name both qualify.
  auto qualified = sql!<^^shop>(SELECT users.name FROM users WHERE users.name = email);
  CHECK(qualified.run(rows).empty());

  // A `{expression}` is evaluated once, when the query is built.
  int calls = 0;
  auto once = sql!<^^shop>(SELECT id FROM orders WHERE id = {++calls});
  CHECK(calls == 1);
  CHECK(once.run(orders) == std::vector<std::tuple<int>>{{1}});
  static_assert(std::is_same_v<decltype(once.where.pred.rhs), sql_lib::param<int>>);

  std::printf("%s\n", failures == 0 ? "ok" : "FAILED");
  return failures != 0;
}
