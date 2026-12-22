// RUN: %clang_cc1 -std=c++23 -fsyntax-only -verify %s
// RUN: %clang_cc1 -std=c++26 -fsyntax-only -verify %s
// RUN: %clang_cc1 -std=c++26 -fsyntax-only -fexperimental-new-constant-interpreter -DBYTECODE -verify %s

// P2686R5 makes a reference bound to an automatic object usable in constant
// expressions, but only in the function of that object. A generic lambda
// odr-uses such a reference and has to capture it, like any other lambda.

struct window {
  int v = 0;
  constexpr void title(int i) { v += i; }
};

namespace captured {
constexpr int by_reference() {
  window w;
  auto &r = w;
  auto f = [&](auto t) { r.title(t); };
  f(3);
  return w.v;
}
static_assert(by_reference() == 3);

constexpr int trailing_return_type() {
  window w;
  window &r = w;
  auto f = [&]<class T>(T t) -> decltype(r.title(t)) { return r.title(t); };
  f(3);
  return w.v;
}
static_assert(trailing_return_type() == 3);

constexpr int by_copy() {
  window w{1};
  auto &r = w;
  auto f = [=](auto t) mutable { r.title(t); return r.v; };
  static_assert(sizeof(f) == sizeof(window));
  w.v = 100;
  return f(3);
}
static_assert(by_copy() == 4);

constexpr int not_dependent() {
  window w;
  auto &r = w;
  auto f = [&](auto) { r.title(3); };
  f(0);
  return w.v;
}
static_assert(not_dependent() == 3);

constexpr int nested() {
  window w;
  auto &r = w;
  auto generic = [&](auto t) { return [&, t](auto u) { r.title(t + u); }; };
  generic(1)(2);
  auto mixed = [&](auto t) {
    return [&, t](int i) { return [&, t, i](auto u) { r.title(t + i + u); }; };
  };
  mixed(1)(2)(3);
  auto outer = [&] { return [&](auto u) { r.title(u); }; };
  outer()(4);
  return w.v;
}
static_assert(nested() == 13);

constexpr int if_constexpr() {
  window w;
  auto &r = w;
  auto f = [&](auto t) {
    if constexpr (sizeof(t) == 1)
      r.title(1);
    else if constexpr (requires { r.title(t); })
      r.title(t);
  };
  f('a');
  f(2);
  return w.v;
}
static_assert(if_constexpr() == 3);

constexpr int requires_clause() {
  window w;
  auto &r = w;
  auto f = [&](auto t) requires requires { r.title(t); } { r.title(t); };
  f(3);
  return w.v;
}
static_assert(requires_clause() == 3);

constexpr int structured_bindings() {
  struct pair { window a; int b; } p{};
  auto &[a, b] = p;
  int array[2] = {};
  auto &[c, d] = array;
  auto f = [&](auto t) { a.title(t); b += t; c += t; d += t; };
  f(3);
  return p.a.v + p.b + array[0] + array[1];
}
static_assert(structured_bindings() == 12);

constexpr int reference_member_bindings() {
  struct refs { window &a; int &b; };
  window w;
  int i = 0;
  refs s{w, i};
  auto &[a, b] = s;
  auto f = [&](auto t) { a.title(t); b += t; };
  f(3);
  return w.v + i;
}
static_assert(reference_member_bindings() == 6);

constexpr int subobjects_and_temporaries() {
  window w;
  int array[3] = {};
  int &member = w.v, &element = array[1];
  const int &temporary = 5;
  auto f = [&](auto t) { member += t; element += t; return temporary; };
  return f(3) + w.v + array[1];
}
static_assert(subobjects_and_temporaries() == 11);

template <class T, class... Us> constexpr int in_template(T x, Us... us) {
  window w;
  auto &r = w;
  T &q = x;
  auto f = [&](auto t) { q += t; (..., [&] { r.title(us + t); }()); };
  f(1);
  return x + w.v;
}
static_assert(in_template(10, 1, 2) == 16);

void parameter(window &p) {
  window w;
  auto &r = w;
  auto explicit_capture = [&r](auto t) { r.title(t); };
  auto not_generic = [&](int t) { r.title(t); };
  auto &q = p;
  auto parameters_object = [&](auto t) { q.title(t); };
  explicit_capture(1), not_generic(1), parameters_object(1);
}
} // namespace captured

#if __cplusplus > 202302L
// The same holds for a constexpr expansion variable with the address of an
// automatic object.
namespace expansion_statements {
constexpr int pointer_by_reference() {
  int x = 1, y = 2, sum = 0;
  template for (constexpr const int *p : {&x, &y}) {
    auto f = [&] { sum += *p; };
    f();
    auto g = [&](auto t) { sum += *p * t; };
    g(10);
  }
  return sum;
}

constexpr int pointer_by_copy() {
  int x = 1, y = 2, sum = 0;
  template for (constexpr const int *p : {&x, &y}) {
    auto f = [=] { return *p; };
    static_assert(sizeof(f) == sizeof(p));
    sum += f();
  }
  return sum;
}
// FIXME: The bytecode interpreter does not evaluate expansion statements over
// addresses of automatic objects, with or without lambdas.
#ifndef BYTECODE
static_assert(pointer_by_reference() == 33);
static_assert(pointer_by_copy() == 3);
#endif
} // namespace expansion_statements
#endif

// A reference to a static object is a constant everywhere: it is not captured
// and does not need a capture-default.
namespace not_captured {
window global;
void f() {
  static window local;
  auto &g = global;
  auto &l = local;
  auto none = [](auto t) { g.title(t); l.title(t); };
  auto by_reference = [&](auto t) { g.title(t); l.title(t); };
  auto by_copy = [=](auto t) { return g.v + l.v + t; };
  static_assert(__is_empty(decltype(none)));
  static_assert(__is_empty(decltype(by_reference)));
  static_assert(__is_empty(decltype(by_copy)));
  none(1), by_reference(1), by_copy(1);
}
} // namespace not_captured

namespace no_capture_default {
void f() {
  window w; // expected-note 0+ {{}}
  auto &r = w; // expected-note 1+ {{'r' declared here}}
  auto f = [](auto t) { r.title(t); }; // expected-error 1+ {{variable 'r' cannot be implicitly captured in a lambda with no capture-default specified}} \
                                       // expected-note 1+ {{}}
  f(1); // expected-note 0+ {{}}
}
} // namespace no_capture_default
