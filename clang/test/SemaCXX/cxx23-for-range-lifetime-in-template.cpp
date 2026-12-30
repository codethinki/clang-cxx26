// RUN: %clang_cc1 -std=c++23 -fsyntax-only -verify %s
// expected-no-diagnostics

// P2718R0: the temporaries of the for-range-initializer live as long as the
// loop. They did not in an instantiation if the initializer is not dependent,
// because '__begin' and '__end' are built when the template is parsed then.

struct Range {
  int Values[2]{1, 5};
  constexpr const int *begin() const { return Values; }
  constexpr const int *end() const { return Values + 2; }
  constexpr const Range &self() const { return *this; }
};
constexpr const Range &id(const Range &R) { return R; }
constexpr const Range &defaultArgument(const Range &R = Range()) { return R; }

template <class T> constexpr int notDependent() {
  int Sum = 0;
  for (int X : Range().self()) Sum += X;
  for (int X : id(Range())) Sum += X;
  for (int X : defaultArgument()) Sum += X;
  for (int X : defaultArgument().self().self()) Sum += X;
  return Sum;
}
static_assert(notDependent<int>() == 24);

template <class T> constexpr int dependent() {
  int Sum = 0;
  for (int X : T().self()) Sum += X;
  for (int X : id(T())) Sum += X;
  return Sum;
}
static_assert(dependent<Range>() == 12);

constexpr int inGenericLambda = [](auto) {
  int Sum = 0;
  for (int X : Range().self()) Sum += X;
  return Sum;
}(0);
static_assert(inGenericLambda == 6);

struct Member {
  template <class T> constexpr int sum() const {
    int Sum = 0;
    for (int I = 0; I < 2; ++I)
      for (int X : Range().self()) Sum += X;
    return Sum;
  }
};
static_assert(Member().sum<int>() == 12);
