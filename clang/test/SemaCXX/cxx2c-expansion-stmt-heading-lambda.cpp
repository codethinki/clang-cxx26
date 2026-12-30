// RUN: %clang_cc1 -std=c++26 -fsyntax-only -verify %s
// expected-no-diagnostics

// The init-statement and the expansion-initializer are evaluated once, only the
// rest of an expansion statement is repeated. A lambda there does not depend on
// the index, and its template parameters have the depth of the context.
// Otherwise the statement stayed dependent, and was expanded zero times.

struct Range {
  int Values[3];
  constexpr const int *begin() const { return Values; }
  constexpr const int *end() const { return Values + 3; }
};
struct Aggregate {
  int A, B, C;
};
template <class T> concept Any = true;
constexpr Range All{{1, 2, 3}};
constexpr Range call(auto F) { return F(); }

// The sum of all elements.
#define SUM(...)                                                               \
  [] {                                                                         \
    int Sum = 0;                                                               \
    template for (__VA_ARGS__) { Sum += M; }                                   \
    return Sum;                                                                \
  }()

namespace initializer {
static_assert(SUM(constexpr int M : [] { return All; }()) == 6);
static_assert(SUM(constexpr int M : call([] { return All; })) == 6);
static_assert(SUM(constexpr int M : [](auto X) {
                return Range{{X, 2, 3}};
              }(1)) == 6);
static_assert(SUM(constexpr int M : []<int N>() {
                return Range{{N, 2, 3}};
              }.template operator()<1>()) == 6);
static_assert(SUM(constexpr int M : [](Any auto X) requires(sizeof(X) == 4) {
                return Range{{X, 2, 3}};
              }(1)) == 6);
static_assert(SUM(constexpr int M : [](auto X) {
                return [=]<class T>(T Y) { return Range{{X, Y, 3}}; }(2);
              }(1)) == 6);
static_assert(SUM(constexpr int M : Range{{
                      [](auto X) { return X; }(1), 2, 3}}) == 6);

// Structured bindings instead of iterators.
static_assert(SUM(constexpr int M : [] { return Aggregate{1, 2, 3}; }()) == 6);
static_assert(SUM(int M : [] { return Aggregate{1, 2, 3}; }()) == 6);
static_assert(SUM(int M : [](auto X) { return Aggregate{X, 2, 3}; }(1)) == 6);

// The elements of a list are repeated.
static_assert(SUM(constexpr int M : {[] { return 1; }(),
                                     [](auto X) { return X; }(2), 3}) == 6);

consteval int captures() {
  Aggregate A{1, 2, 3};
  template for (int &M : [&]() -> Aggregate & { return A; }()) { M *= 2; }
  return A.A + A.B + A.C;
}
static_assert(captures() == 12);

struct Member {
  int K = 1;
  constexpr int sum() const {
    int Sum = 0;
    template for (int M : [this](auto X) { return Aggregate{K, X, 3}; }(2)) {
      Sum += M;
    }
    return Sum;
  }
};
static_assert(Member().sum() == 6);

template <class T> constexpr int inTemplate() {
  int Sum = 0;
  template for (constexpr T M : [](auto X) {
                  return [=]<class U>(U Y) {
                    return Range{{X, Y, sizeof(T) - 1}};
                  }(2);
                }(1)) {
    Sum += [](auto X) { return X + M; }(0);
  }
  template for (constexpr int M : Range{{[](auto X) { return X; }(1), 2, 3}}) {
    Sum += M;
  }
  template for (int M : Aggregate{[](auto X) { return X; }(1), 2, 3}) {
    Sum += M;
  }
  return Sum;
}
static_assert(inTemplate<int>() == 18);

// The elements of a list are in the template.
template <class T> constexpr int listInTemplate(T Factor) {
  int Sum = 0;
  template for (T M : {[&] { return Factor; }(),
                       [=](T X) { return X * Factor; }(2),
                       [=](auto X) { return X * Factor; }(3)}) {
    Sum += M;
  }
  return Sum;
}
static_assert(listInTemplate(1) == 6);

template <class... Ts> constexpr int pack(Ts... Args) {
  int Sum = 0;
  template for (int M : [](auto... Xs) { return Aggregate{Xs...}; }(Args...)) {
    Sum += M;
  }
  return Sum;
}
static_assert(pack(1, 2, 3) == 6);

constexpr int inGenericLambda = [](Any auto Factor) {
  int Sum = 0;
  template for (constexpr int M : [](Any auto X)
                    requires(sizeof(X) == sizeof(Factor))
                {
                  return Range{{X, 2, 3}};
                }(1)) {
    Sum += M * Factor;
  }
  return Sum;
}(1);
static_assert(inGenericLambda == 6);

// The initializer of a nested statement depends on the index of the outer one.
consteval int nested() {
  int Sum = 0;
  template for (constexpr int K : [] { return Range{{0, 1, 2}}; }()) {
    template for (constexpr int M : [](auto X) {
                    return Range{{X * K, 2, 3}};
                  }(1)) {
      Sum += M;
    }
  }
  return Sum;
}
static_assert(nested() == 18);

consteval int nestedTwice() {
  int Sum = 0;
  template for (constexpr int K : {0, 1}) {
    template for (constexpr int J : {0, 1}) {
      template for (constexpr int M : [](auto X) {
                      return Range{{X * K * J, 2, 3}};
                    }(1)) {
        Sum += M;
      }
      template for (constexpr int M : {[](auto X) { return X * K * J; }(1)}) {
        Sum += M;
      }
    }
  }
  return Sum;
}
static_assert(nestedTwice() == 22);

consteval int nestedInInitializer() {
  int Sum = 0;
  template for (constexpr int M : [](auto X) {
                  Range Result{};
                  int I = 0;
                  template for (constexpr int K : [](auto Y) {
                                  return Range{{Y, 2, 3}};
                                }(1)) {
                    Result.Values[I++] = K * X;
                  }
                  return Result;
                }(1)) {
    Sum += M;
  }
  return Sum;
}
static_assert(nestedInInitializer() == 6);
} // namespace initializer

namespace init_statement {
static_assert(SUM(constexpr auto F = [] { return All; };
                  constexpr int M : F()) == 6);
static_assert(SUM(constexpr auto F = [](auto X) { return Range{{X, 2, 3}}; };
                  constexpr int M : F(1)) == 6);
static_assert(SUM(constexpr int One = [] { return 1; }();
                  constexpr int M : Range{{One, 2, 3}}) == 6);
static_assert(SUM(using F = decltype([](auto X) { return X; });
                  constexpr int M : Range{{F{}(1), 2, 3}}) == 6);
// The ':' of a conditional operator is not that of the statement.
static_assert(SUM(constexpr int One = sizeof(int) == 4 ? 1 : 2;
                  constexpr int M : Range{{One, 2, 3}}) == 6);

consteval int usedInBody() {
  int Sum = 0;
  template for (auto Add = [&](auto X) { Sum += X; };
                constexpr int M : {1, 2, 3}) {
    Add(M);
  }
  template for ([&](auto X) { Sum += X; }(1); constexpr int M : All) {
    Sum += M;
  }
  return Sum;
}
static_assert(usedInBody() == 13);

template <class T> constexpr int inTemplate() {
  int Sum = 0;
  template for (constexpr auto F = [](T X) { return Range{{X, 2, 3}}; };
                constexpr int M : F(1)) {
    Sum += M;
  }
  template for (auto Add = [&](auto X) { Sum += X; }; constexpr int M : All) {
    Add(M);
  }
  return Sum;
}
static_assert(inTemplate<int>() == 12);

consteval int nested() {
  int Sum = 0;
  template for (constexpr int K : {0, 1}) {
    template for (constexpr auto F = [](auto X) {
                    return Range{{X * K, 2, 3}};
                  };
                  constexpr int M : F(1)) {
      Sum += M;
    }
  }
  return Sum;
}
static_assert(nested() == 11);
} // namespace init_statement

// The type of the variable is in the template, as before.
template <class T> constexpr int variable() {
  int Sum = 0;
  template for (constexpr decltype([](auto X) { return X; }(1)) M : All) {
    Sum += M;
  }
  return Sum;
}
static_assert(variable<int>() == 6);
