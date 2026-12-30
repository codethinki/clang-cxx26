// RUN: %clang_cc1 -std=c++26 -fsyntax-only -verify %s

// [stmt.expand]: a destructuring expansion statement declares its bindings with
// 'constexpr(opt) auto&& [u0, ...] = (expansion-initializer);', whatever the
// type of the expansion variable is. The expansion variable is initialized with
// ui if the expansion-initializer is an lvalue, otherwise with
// static_cast<decltype(ui)&&>(ui) (CWG3149).

template <class T, class U> constexpr bool Same = false;
template <class T> constexpr bool Same<T, T> = true;

struct Aggregate {
  int A, B, C;
};
struct MoveOnly {
  int Value;
  constexpr MoveOnly(int Value) : Value(Value) {}
  constexpr MoveOnly(MoveOnly &&Other) : Value(Other.Value) { Other.Value = 0; }
};
struct MoveOnlyAggregate {
  MoveOnly A, B;
};
struct NonCopyable {
  int A = 1, B = 2;
  constexpr NonCopyable() {}
  NonCopyable(const NonCopyable &) = delete;
};

namespace std {
using size_t = decltype(sizeof(0));
template <class> struct tuple_size;
template <size_t, class> struct tuple_element;
} // namespace std

template <class T> struct Tuple {
  T Values[2];
  template <std::size_t I> constexpr T &get() & { return Values[I]; }
  template <std::size_t I> constexpr const T &get() const & {
    return Values[I];
  }
  template <std::size_t I> constexpr T &&get() && {
    return static_cast<T &&>(Values[I]);
  }
  template <std::size_t I> constexpr const T &&get() const && {
    return static_cast<const T &&>(Values[I]);
  }
};
template <class T> struct std::tuple_size<Tuple<T>> {
  static constexpr size_t value = 2;
};
template <class T> struct std::tuple_size<const Tuple<T>> {
  static constexpr size_t value = 2;
};
template <std::size_t I, class T> struct std::tuple_element<I, Tuple<T>> {
  using type = T;
};
template <std::size_t I, class T> struct std::tuple_element<I, const Tuple<T>> {
  using type = const T;
};

// A reference to const was rejected for every temporary.
consteval int constReference() {
  int Sum = 0;
  template for (const auto &X : Aggregate{1, 2, 3}) { Sum += X; }
  template for (const int &X : Aggregate{1, 2, 3}) { Sum += X; }
  template for (const auto &X : Tuple<int>{{1, 2}}) { Sum += X; }
  template for (const auto &X : NonCopyable{}) { Sum += X; }
  template for (const auto &X : MoveOnlyAggregate{1, 2}) { Sum += X.Value; }
  Aggregate A{1, 2, 3};
  template for (const auto &X : static_cast<Aggregate &&>(A)) { Sum += X; }
  return Sum;
}
static_assert(constReference() == 6 + 6 + 3 + 3 + 3 + 6);

template <class T> constexpr int constReferenceInTemplate(T Value) {
  int Sum = 0;
  template for (const auto &X : T(Value)) { Sum += X; }
  return Sum;
}
static_assert(constReferenceInTemplate(Aggregate{1, 2, 3}) == 6);
static_assert(constReferenceInTemplate(Tuple<int>{{1, 2}}) == 3);

// The bindings name the elements of an lvalue, not those of a copy.
consteval int noCopy() {
  Aggregate A{1, 2, 0};
  int Sum = 0;
  template for (auto X : A) {
    Sum += X;
    A.C = 3;
  }
  Tuple<int> T{{1, 0}};
  template for (auto X : T) {
    Sum += X;
    T.Values[1] = 2;
  }
  NonCopyable N;
  template for (auto X : N) { Sum += X; }
  return Sum;
}
static_assert(noCopy() == 6 + 3 + 3);

consteval int moved() {
  int Sum = 0;
  template for (auto X : MoveOnlyAggregate{1, 2}) { Sum += X.Value; }
  template for (auto X : Tuple<MoveOnly>{{1, 2}}) { Sum += X.Value; }
  template for (auto &&X : Aggregate{1, 2, 3}) {
    static_assert(Same<decltype(X), int &&>);
  }
  template for (auto &&X : Tuple<int>{{1, 2}}) {
    static_assert(Same<decltype(X), int &&>);
  }
  Aggregate A{};
  template for (auto &&X : A) { static_assert(Same<decltype(X), int &>); }
  const Tuple<int> T{};
  template for (auto &&X : T) { static_assert(Same<decltype(X), const int &>); }
  return Sum;
}
static_assert(moved() == 6);

consteval int bitFields() {
  struct BitFields {
    int A : 4, B : 4;
  };
  int Sum = 0;
  template for (auto X : BitFields{1, 2}) { Sum += X; }
  template for (const auto &X : BitFields{1, 2}) { Sum += X; }
  return Sum;
}
static_assert(bitFields() == 6);

// A constexpr variable for an element of a temporary is usable in constant
// expressions.
void constexprVariable() {
  template for (constexpr auto X : Aggregate{1, 2, 3}) { static_assert(X > 0); }
  template for (constexpr auto X : Tuple<int>{{1, 2}}) { static_assert(X > 0); }
  template for (constexpr const auto &X : Aggregate{1, 2, 3}) {
    static_assert(X > 0);
  }
  template for (constexpr const auto &X : Tuple<int>{{1, 2}}) {
    static_assert(X > 0);
  }
  constexpr Aggregate A{1, 2, 3};
  template for (constexpr auto X : A) { static_assert(X > 0); }
  template for (constexpr const auto &X : A) { static_assert(X > 0); }
}

void nonConstReference() {
  template for (auto &X : MoveOnlyAggregate{1, 2}) {} // expected-error 2 {{non-const lvalue reference to type 'MoveOnly' cannot bind to a temporary of type 'MoveOnly'}} \
                                                      // expected-note 2 {{in instantiation of expansion statement requested here}}
}
