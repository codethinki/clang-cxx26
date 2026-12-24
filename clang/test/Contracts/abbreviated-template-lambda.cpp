// RUN: %clang_cc1 -std=c++26 -fsyntax-only -verify %s
// expected-no-diagnostics

// A lambda in the contract of an abbreviated function template is one template
// level deeper than the function, and its closure type is dependent.

constexpr bool generic(auto n) pre([](auto x) { return x == 1; }(n)) {
  return true;
}
static_assert(generic(1));

constexpr bool capture(auto n) pre([&](auto x) { return x == n; }(1)) {
  return true;
}
static_assert(capture(1));

constexpr bool not_generic(auto n) pre([&](int x) { return x == n; }(1)) {
  return true;
}
static_assert(not_generic(1));

constexpr bool declared(auto n) pre([&](auto x) { return x == n; }(1));
constexpr bool declared(auto n) { return true; }
static_assert(declared(1));

template <class T> constexpr bool mixed(T n, auto m)
    pre([&](auto x) { return x == n && x == m; }(1)) {
  return true;
}
static_assert(mixed(1, 1L));

constexpr auto result(auto n) post(r: [&](auto x) { return x == r; }(1)) {
  return n;
}
static_assert(result(1) == 1);

struct S {
  constexpr bool member(auto n) pre([&](auto x) { return x == n; }(1));
};
constexpr bool S::member(auto n) { return true; }
static_assert(S{}.member(1));
