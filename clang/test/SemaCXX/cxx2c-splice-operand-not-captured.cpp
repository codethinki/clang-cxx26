// RUN: %clang_cc1 -std=c++26 -fsyntax-only -verify %s
// expected-no-diagnostics

// The operand of a splice is a constant expression, so naming a variable in it
// is not an odr-use, and a lambda does not capture the variable. This was only
// the case outside of templates.

int variable = 0;
struct pair { int a, b; };

template <class T> int in_template(pair p) {
  constexpr auto type = ^^T;
  constexpr auto object = ^^variable;
  constexpr auto member = ^^pair::a;
  auto none = [] {
    typename [:type:] x = 1;
    return sizeof(typename [:type:]) + [:object:] + x;
  };
  static_assert(sizeof(none) == 1);
  auto by_copy = [=] { return sizeof(typename [:type:]) + p.[:member:]; };
  static_assert(sizeof(by_copy) == sizeof(pair));
  return none() + by_copy();
}
int use(pair p) { return in_template<int>(p); }

int in_expansion_statement(pair p) {
  int r = 0;
  template for (constexpr auto member : {^^pair::a, ^^pair::b}) {
    auto add = [&] { r += p.[:member:]; };
    static_assert(sizeof(add) == 2 * sizeof(void *));
    add();
  }
  template for (constexpr auto type : {^^int, ^^char}) {
    r += [] { return sizeof(typename [:type:]); }();
  }
  return r;
}
