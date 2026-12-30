// RUN: %clang_cc1 -std=c++26 -fsyntax-only -verify %s
// expected-no-diagnostics

// [class.temporary]: a temporary in the expansion-initializer of an iterating
// or destructuring expansion statement persists for the lifetime of the
// reference that is initialized by the expansion-initializer, if any. The
// evaluation of a static_assert fails if it is used after its destruction.

struct Value {
  int Number;
  constexpr Value(int Number) : Number(Number) {}
  constexpr ~Value() {}
};
struct Range {
  int Values[2]{1, 5};
  constexpr const int *begin() const { return Values; }
  constexpr const int *end() const { return Values + 2; }
  constexpr const Range &self() const { return *this; }
  constexpr Range &&move() { return static_cast<Range &&>(*this); }
  constexpr ~Range() {}
};
struct Aggregate {
  int A = 1, B = 5;
  constexpr const Aggregate &self() const { return *this; }
  constexpr Aggregate &&move() { return static_cast<Aggregate &&>(*this); }
  constexpr ~Aggregate() {}
};
struct References {
  const Value &A, &B;
};
constexpr References refer(const Value &A = 1, const Value &B = 5) {
  return {A, B};
}
template <class T> constexpr const T &id(const T &X) { return X; }

#define SUM_ALL                                                                \
  int Sum = 0;                                                                 \
  template for (int X : RANGE().self()) { Sum += X; }                          \
  template for (const int &X : id(RANGE())) { Sum += X; }                      \
  template for (auto &&X : RANGE().move()) { Sum += X; }                       \
  template for (int X : RANGE()) { Sum += X; }                                 \
  template for (int X : AGGREGATE().self()) { Sum += X; }                      \
  template for (const int &X : id(AGGREGATE())) { Sum += X; }                  \
  template for (auto &&X : AGGREGATE().move()) { Sum += X; }                   \
  template for (const auto &X : refer(VALUE(1), VALUE(5))) { Sum += X.Number; }\
  template for (auto &&X : refer()) { Sum += X.Number; }                       \
  return Sum

#define RANGE Range
#define AGGREGATE Aggregate
#define VALUE Value
constexpr int function() { SUM_ALL; }
static_assert(function() == 9 * 6);

template <class T> constexpr int notDependent() { SUM_ALL; }
static_assert(notDependent<int>() == 9 * 6);

constexpr int GenericLambda = [](auto) { SUM_ALL; }(0);
static_assert(GenericLambda == 9 * 6);

constexpr int nested() {
  int Total = 0;
  template for (constexpr int I : {1, 2}) {
    Total += I * [] { SUM_ALL; }();
    template for (int X : Range().self()) { Total += X; }
    template for (const auto &X : refer(1, 5)) { Total += X.Number; }
  }
  return Total;
}
static_assert(nested() == 3 * 9 * 6 + 2 * 12);

#undef RANGE
#undef AGGREGATE
#undef VALUE
#define RANGE R
#define AGGREGATE A
#define VALUE V
template <class R, class A, class V> constexpr int dependent() { SUM_ALL; }
static_assert(dependent<Range, Aggregate, Value>() == 9 * 6);
