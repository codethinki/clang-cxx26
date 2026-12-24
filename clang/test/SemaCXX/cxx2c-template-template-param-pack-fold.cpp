// RUN: %clang_cc1 -std=c++26 -fsyntax-only -verify %s

// A fold expression over a pack of concept or variable template parameters
// (P2841R7).

template <class T> concept small = sizeof(T) < 8;
template <class T> concept any = true;
template <class T> concept large = sizeof(T) >= 8; // expected-note + {{}}
template <class T> constexpr bool is_small = sizeof(T) < 8;
template <class T> constexpr bool is_int = __is_same(T, int);

// In a concept, as an expression.
template <class T, template <class> concept... C> concept all = (C<T> && ...);
template <class T, template <class> concept... C> concept some = (C<T> || ...);
template <class T, template <class> concept... C> concept all_init = (true && ... && C<T>);
static_assert(all<int, small, any>);
static_assert(!all<int, small, large>);
static_assert(!all<int, large, small>);
static_assert(all<int>);
static_assert(some<int, large, small>);
static_assert(!some<int, large, large>);
static_assert(!some<int>);
static_assert(all_init<int, small, any>);
static_assert(!all_init<int, any, large>);

template <class T, template <class> auto... V> concept all_true = (V<T> && ...);
static_assert(all_true<int, is_small, is_int>);
static_assert(!all_true<char, is_small, is_int>);

template <class T, template <class> concept... C> constexpr bool all_value = (C<T> && ...);
static_assert(all_value<int, small, any>);
static_assert(!all_value<int, any, large>);
template <class T, template <class> concept... C> constexpr int count = (0 + ... + (C<T> ? 1 : 0));
static_assert(count<int, small, any, large> == 2);
template <class T, template <class> auto... V> constexpr bool all_true_value = (V<T> && ...);
static_assert(all_true_value<int, is_small, is_int>);
static_assert(!all_true_value<char, is_small, is_int>);

// In a requires-clause.
template <template <class> concept... C, class T>
  requires(C<T> && ...) // expected-note + {{}}
constexpr int f(T) { // expected-note {{candidate template ignored: constraints not satisfied}}
  return sizeof...(C);
}
static_assert(f(1) == 0);
static_assert(f<small, any>(1) == 2);
int e1 = f<small, large>(1); // expected-error {{no matching function for call to 'f'}}

template <template <class> concept... C> struct outer {
  template <class T>
    requires(C<T> && ...) // expected-note + {{}}
  struct inner {};
};
outer<small, any>::inner<int> i1;
outer<small, large>::inner<int> i2; // expected-error {{constraints not satisfied for class template 'inner'}}

// Together with a pack of types.
template <template <class> concept... C> struct each {
  template <class... T>
    requires(C<T> && ...)
  static constexpr bool matches(T...) { return true; }
  static constexpr bool matches(...) { return false; }
};
static_assert(each<small, large>::matches(1, 1.0));
static_assert(!each<small, large>::matches(1.0, 1));
