// RUN: %clang_cc1 -std=c++26 -fsyntax-only -verify -Wall %s
// RUN: %clang_cc1 -std=c++26 -triple x86_64-linux-gnu -emit-llvm -DNO_ERRORS %s -o - | FileCheck %s
// RUN: %clang_cc1 -std=c++26 -triple x86_64-windows-msvc -emit-llvm -DNO_ERRORS %s -o /dev/null

// The contract of the first declaration is rebuilt for a definition that omits
// it. The lambdas have to keep their closure types: other parts of the
// predicate depend on them, such as the specialization call<closure type>.

template <class F> constexpr bool call(int a, F f) { return f(a); }
template <class F> struct Box {
  F f;
  constexpr bool operator()(int a) const { return f(a); }
};

constexpr bool no_capture(int n) pre(call(n, [](int x) { return x == 1; }));
constexpr bool no_capture(int n) { return true; }
static_assert(no_capture(1));

constexpr bool copy(int n) pre(call(1, [n](int x) { return x == n; }))
    pre(call(1, [=](int x) { return x == n; }));
constexpr bool copy(int k) { return true; }
static_assert(copy(1));

constexpr bool reference(int n) pre(call(1, [&n](int x) { return x == n; }))
    pre(call(1, [&](int x) { return x == n; }));
constexpr bool reference(int const k) { return true; }
static_assert(reference(1));

constexpr bool init_capture(int n)
    pre(call(1, [m = n + 1](int x) { return x + 1 == m; }))
    pre(call(1, [m(n), k{n}](int x) { return x == m && x == k; }))
    pre(call(1, [&m = n](int x) { return x == m; }));
constexpr bool init_capture(int n) { return true; }
static_assert(init_capture(1));

constexpr int result(int const n)
    post(r: call(n, [r](int x) { return x == r; }))
    post(r: call(n, [&](int x) { return x == r && x == n; }));
constexpr int result(int const n) { return n; }
static_assert(result(1) == 1);

constexpr bool deduced_class(int n) pre(Box{[](int x) { return x == 1; }}(n))
    pre(Box{[&](int x) { return x == n; }}(1));
constexpr bool deduced_class(int n) { return true; }
static_assert(deduced_class(1));

constexpr bool nested(int n) pre(call(n, [&](int x) {
  return call(x, [&](int y) { return y == n; });
}));
constexpr bool nested(int n) { return true; }
static_assert(nested(1));

constexpr bool local_class(int n) pre(call(n, [&](int x) {
  struct Local { int v; };
  Local l{x};
  return l.v == n;
}));
constexpr bool local_class(int n) { return true; }
static_assert(local_class(1));

constexpr bool in_decltype(int n)
    pre(call(n, decltype([](int x) { return x == 1; }){}));
constexpr bool in_decltype(int n) { return true; }
static_assert(in_decltype(1));

constexpr bool pointer(int a, bool (*p)(int)) { return p(a); }
constexpr bool to_pointer(int n) pre(pointer(n, [](int x) { return x == 1; }));
constexpr bool to_pointer(int n) { return true; }
static_assert(to_pointer(1));

struct S {
  int m = 1;
  constexpr bool this_capture(int n) const
      pre(call(n, [this](int x) { return x == m; }))
      pre(call(n, [*this](int x) { return x == m; }))
      pre(call(n, [&](int x) { return x == m && x == n; }));
  constexpr bool not_const(int n) pre(call(n, [this](int x) { return x == m; }));
  friend constexpr bool friend_function(int n)
      pre(call(n, [](int x) { return x == 1; }));
};
constexpr bool S::this_capture(int n) const { return true; }
static_assert(S{}.this_capture(1));
constexpr bool S::not_const(int n) { return true; }
static_assert(S{}.not_const(1));
constexpr bool friend_function(int n) { return true; }
static_assert(friend_function(1));

constexpr bool twice(int n) pre(call(1, [&](int x) { return x == n; }));
constexpr bool twice(int n);
constexpr bool twice(int n) { return true; }
static_assert(twice(1));

// The copy in the closure is destroyed.
struct Counted {
  int &alive;
  constexpr Counted(int &alive) : alive(alive) { ++alive; }
  constexpr Counted(Counted const &o) : alive(o.alive) { ++alive; }
  constexpr ~Counted() { --alive; }
};
constexpr bool destroyed(Counted const &c)
    pre(call(0, [c](int) { return c.alive >= 2; }));
constexpr bool destroyed(Counted const &c) { return c.alive == 1; }
static_assert([] {
  int alive = 0;
  bool ok = destroyed(Counted(alive));
  return ok && alive == 0;
}());

// A deduced return type: the contract is rebuilt once the type is known.
constexpr auto deduced(int const n) pre(call(n, [&](int x) { return x == n; }))
    post(r: r == 1 && call(n, [](int x) { return x == 1; }))
    post(r: call(n, [r](int x) { return x == r; }))
    post(r: [&](int x) { return x == r; }(n))
    post(r: [&](auto x) { return x == r; }(n)) {
  return n;
}
static_assert(deduced(1) == 1);

template <class T> constexpr auto deduced_template(T const n)
    post(r: call(n, [&](int x) { return x == r; }))
    post(r: [&](auto x) { return x == r; }(n)) {
  return n;
}
static_assert(deduced_template(1) == 1);

constexpr int in_lambda(int k) {
  auto l = [&](int const n) pre(call(n, [&](int x) { return x == k; }))
      post(r: call(n, [&](int x) { return x == r && x == k; })) { return k; };
  auto g = [&](auto const n) pre(call(n, [&](int x) { return x == k; }))
      post(r: call(n, [&](int x) { return x == r && x == k; })) { return k; };
  return l(1) + g(1);
}
static_assert(in_lambda(1) == 2);

#ifndef NO_ERRORS
constexpr bool violated(int n)
    pre(call(1, [&](int x) { return x == n; })); // expected-error {{contract failed during execution of constexpr function}}
constexpr bool violated(int n) { return true; }
static_assert(violated(2)); // expected-error {{not an integral constant expression}} \
                            // expected-note {{in call to 'violated(2)'}}

// The body of the lambda is not analyzed again.
bool once(int n) pre([](int x) {
  int unused; // expected-warning {{unused variable 'unused'}}
  return x == 1;
}(n));
bool once(int n) { return true; }
#endif

// The parameter of the definition is captured.
// CHECK-LABEL: define {{.*}} @_Z4emiti(
bool emit(int first) pre(call(1, [&](int x) { return x == first; }));
bool emit(int second) { return true; }
// CHECK: [[CAPTURE:%.*]] = getelementptr inbounds nuw %class.anon{{.*}}, ptr %{{.*}}, i32 0, i32 0
// CHECK-NEXT: store ptr %second.addr, ptr [[CAPTURE]]
