// RUN: %clang_cc1 -std=c++20 -fsyntax-only -verify=expected,cxx20 -DCXX20 %s
// RUN: %clang_cc1 -std=c++26 -fsyntax-only -verify=expected,cxx26 %s

// Class template argument deduction for a member alias template whose
// parameters are constrained with the parameters of the enclosing class.

template <class T, class U> concept different = !__is_same(T, U); // expected-note + {{}}
template <class T, class U, class V> concept same_but_not = __is_same(T, U) && !__is_same(T, V); // expected-note + {{}}
template <class T> struct box { box(T); };

template <class U> struct outer {
  template <different<U> T> using alias = box<T>; // expected-note + {{}}
  template <class V> struct inner {
    template <same_but_not<U, V> T> using alias = box<T>; // expected-note + {{}}
  };
};
outer<char>::alias a(1);
static_assert(__is_same(decltype(a), box<int>));
outer<int>::alias b(1); // expected-error {{no viable constructor or deduction guide}}
outer<int>::inner<char>::alias c(1);
static_assert(__is_same(decltype(c), box<int>));
outer<char>::inner<int>::alias d(1); // expected-error {{no viable constructor or deduction guide}}

template <class T> concept small = sizeof(T) < 8; // expected-note + {{}}
template <class U> struct unrelated {
  template <small T> using alias = box<T>; // expected-note + {{}}
};
unrelated<double>::alias n(1);
unrelated<int>::alias o(1.0); // expected-error {{no viable constructor or deduction guide}}

template <class A, class B> struct partial;
template <class U> struct partial<int, U *> {
  template <different<U> T> using alias = box<T>; // expected-note + {{}}
};
partial<int, char *>::alias e(1);
partial<int, int *>::alias f(1); // expected-error {{no viable constructor or deduction guide}}

#ifndef CXX20
// The constraint is a parameter itself (P2841R7).
template <class... T> struct tuple { tuple(T...); };

template <template <class> concept C> struct constrained {
  template <C T> using alias = box<T>; // cxx26-note + {{}}
  template <C... T> using pack = tuple<T...>;
};
constrained<small>::alias g(1);
static_assert(__is_same(decltype(g), box<int>));
constrained<small>::alias h(1.0); // cxx26-error {{no viable constructor or deduction guide}}
constrained<small>::pack i(1, 'c');
static_assert(__is_same(decltype(i), tuple<int, char>));

template <template <class, class> concept C, class U> struct with_argument {
  template <C<U> T> using alias = box<T>; // cxx26-note + {{}}
};
with_argument<different, char>::alias j(1);
with_argument<different, int>::alias k(1); // cxx26-error {{no viable constructor or deduction guide}}

// The placeholder of a template parameter.
template <class P> struct nonnull;
template <class T> struct nonnull<T *> {
  constexpr nonnull(T *p) : p(p) {}
  T *p;
};
template <class T> nonnull(T *) -> nonnull<T *>;
template <template <class> concept C> struct pointers {
  template <C T> using to = nonnull<T *>;
};
template <pointers<small>::to P> int read() { return *P.p; }
int variable;
int l = read<&variable>();

// The concept is a parameter of the alias template, which is not deducible.
template <template <class> concept C, C T> using undeducible = box<T>; // cxx26-note + {{}}
undeducible m(1); // cxx26-error {{no viable constructor or deduction guide}}
#endif
