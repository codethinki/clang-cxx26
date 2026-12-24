//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17, c++20, c++23

// members_of(r) for a namespace returns the members declared in every block of the
// namespace ([meta.reflection.member.queries]), including
//  - members of the blocks that precede a block whose first declaration belongs to another scope, and
//  - an entity whose first declaration is a friend declaration (not members-of-eligible).

#include <meta>

namespace N {
inline namespace I {
struct A {
  void f();
};
} // namespace I
} // namespace N

// The first declaration of this block is an out-of-line member function definition: its
// semantic context is the class A, not the namespace.
namespace N {
inline namespace I {
void A::f() {}
struct B {};
} // namespace I
} // namespace N

namespace N {
inline namespace I {
struct Owner {
  friend class Friended;
};
} // namespace I
} // namespace N

namespace N {
inline namespace I {
class Friended {};
struct C {};
} // namespace I
} // namespace N

// A friend declaration is not members-of-eligible: neither a class that is only declared as a friend nor a hidden
// friend function is a member of the namespace.
namespace N {
inline namespace I {
struct Owner2 {
  friend class OnlyFriend;
  friend void hidden_friend(Owner2) {}
};
} // namespace I
} // namespace N

consteval bool has(std::meta::info ns, std::string_view name) {
  for (auto m : std::meta::members_of(ns, std::meta::access_context::unchecked()))
    if (std::meta::has_identifier(m) && std::meta::identifier_of(m) == name)
      return true;
  return false;
}

static_assert(has(^^N::I, "A"));
static_assert(has(^^N::I, "B"));
static_assert(has(^^N::I, "C"));
static_assert(has(^^N::I, "Owner"));
static_assert(has(^^N::I, "Friended"));

static_assert(has(^^N::I, "Owner2"));
static_assert(!has(^^N::I, "OnlyFriend"));
static_assert(!has(^^N::I, "hidden_friend"));

consteval int count(std::meta::info ns, std::string_view name) {
  int n = 0;
  for (auto m : std::meta::members_of(ns, std::meta::access_context::unchecked()))
    if (std::meta::has_identifier(m) && std::meta::identifier_of(m) == name)
      ++n;
  return n;
}
static_assert(count(^^N::I, "Friended") == 1);

// A function is one member, however many blocks of the namespace declare it.
namespace functions {
int two_blocks();
int three_blocks(int);
int same_block();
int same_block() { return 1; }
int overloaded(int);
int outside();
void declares_locally();
extern "C" int c_function();
} // namespace functions
namespace functions {
int two_blocks() { return 1; }
int three_blocks(int);
int overloaded(char);
void declares_locally() {
  extern int local_first();
  extern int local_first_variable;
}
extern "C" int c_function();
} // namespace functions
namespace functions {
int three_blocks(int) { return 1; }
int local_first() { return 1; }
int local_first_variable = 1;
} // namespace functions
int functions::outside() { return 1; }

static_assert(count(^^functions, "two_blocks") == 1);
static_assert(count(^^functions, "three_blocks") == 1);
static_assert(count(^^functions, "same_block") == 1);
static_assert(count(^^functions, "overloaded") == 2);
static_assert(count(^^functions, "outside") == 1);
static_assert(count(^^functions, "declares_locally") == 1);
static_assert(count(^^functions, "c_function") == 1);
static_assert(count(^^functions, "local_first") == 1);
static_assert(count(^^functions, "local_first_variable") == 1);

consteval bool lists(std::meta::info ns, std::meta::info entity) {
  for (auto m : std::meta::members_of(ns, std::meta::access_context::unchecked()))
    if (m == entity)
      return true;
  return false;
}
static_assert(lists(^^functions, ^^functions::two_blocks));
static_assert(lists(^^functions, ^^functions::three_blocks));
static_assert(lists(^^functions, ^^functions::outside));

int main(int, char**) { return 0; }
