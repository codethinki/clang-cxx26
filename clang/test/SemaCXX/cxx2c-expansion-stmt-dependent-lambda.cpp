// RUN: %clang_cc1 -std=c++26 -fsyntax-only -verify %s
// expected-no-diagnostics

// An expansion statement with a range that is not dependent is expanded in the
// template that contains it. A lambda in the body stays dependent, also if it
// is evaluated or not evaluated at compile time.

template <class A, class B, class F> constexpr void call(A &a, B b, F f) {
  f(a, b);
}

template <class T> consteval int array() {
  int all = 0;
  static constexpr int arr[] = {1, 2, 3};
  template for (constexpr auto m : arr) {
    call(all, m, [](auto &x, auto y) { x += y; });
  }
  return all;
}
static_assert(array<int>() == 6);

template <class T> consteval int init_list(T p) {
  int all = 0;
  template for (auto m : {1, 2, 3}) {
    all += [&](auto y) { return [&](auto z) { return y + z; }(m); }(p);
  }
  return all;
}
static_assert(init_list(1) == 9);

consteval int abbreviated(auto p) {
  int all = 0;
  template for (constexpr auto m : {1, 2, 3}) {
    all += [&]<class X>(X x) { return x * p; }(m);
  }
  return all;
}
static_assert(abbreviated(2) == 12);

template <class T> constexpr int if_consteval() {
  int all = 0;
  if consteval {
    template for (constexpr auto m : {1, 2, 3}) {
      all += [](auto x) { return x; }(m);
    }
  }
  return all;
}
static_assert(if_consteval<int>() == 6);

template <int N> constexpr int value = N;
template <class T> constexpr int constant_expressions() {
  int all = 0;
  template for (constexpr auto m : {1, 2, 3}) {
    static_assert([](auto x) { return x > 0; }(m));
    if constexpr ([](auto x) { return x > 1; }(m))
      all += value<[](auto x) { return x; }(m)>;
    decltype([](auto x) { return x; }(m)) copy = m;
    all += copy;
  }
  return all;
}
static_assert(constant_expressions<int>() == 11);

// The expansion of the inner statement is a part of the outer one.
consteval int nested() {
  int all = 0;
  template for (constexpr auto m : {1, 2}) {
    template for (constexpr auto n : {1, 2}) {
      all += [](auto x) { return x; }(n) * m;
    }
  }
  return all;
}
static_assert(nested() == 9);

// The lambda depends on the index only through its context.
consteval int constant_argument() {
  int all = 0;
  template for (constexpr auto m : {1, 2, 3}) {
    decltype([](auto x) { return x; }(2)) two = 2;
    all += [](auto x) { return x; }(two);
  }
  return all;
}
static_assert(constant_argument() == 6);

template <class T> consteval int constant_argument_in_template() {
  int all = 0;
  template for (constexpr auto m : {1, 2, 3}) {
    all += [](auto x) { return x; }(2);
  }
  return all;
}
static_assert(constant_argument_in_template<int>() == 6);

// The arguments of a concept are not dependent.
template <int N> concept positive = [](auto x) { return x > 0; }(N);
template <class T> consteval int concepts() {
  int all = 0;
  template for (constexpr auto m : {1, 2, 3}) {
    static_assert(positive<1>);
    if constexpr (positive<m - 1>)
      all += m;
  }
  return all;
}
static_assert(concepts<int>() == 5);
