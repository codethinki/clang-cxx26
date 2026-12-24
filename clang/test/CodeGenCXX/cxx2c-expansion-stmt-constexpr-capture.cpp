// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++26 -O2 -emit-llvm -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple x86_64-pc-windows-msvc -std=c++26 -O2 -emit-llvm -o - %s | FileCheck %s

// A lambda in an expansion statement that odr-uses a constexpr local variable
// captures it. It used to refer to a variable that nothing initializes, so it
// read zero.

struct view { int n; };
constexpr int get(const view &v) { return v.n; }
constexpr int get(const int &i) { return i; }

#define EXPAND(NAME, CAPTURE, PARAMETER, ARGUMENT)                             \
  extern "C" int NAME() {                                                      \
    int r = 0;                                                                 \
    template for (constexpr int i : {3, 4}) {                                  \
      constexpr view v{i};                                                     \
      auto l = [CAPTURE](PARAMETER) { return get(v); };                        \
      r = r * 10 + l(ARGUMENT);                                                \
    }                                                                          \
    return r;                                                                  \
  }

// CHECK-LABEL: define {{.*}}i32 @by_copy()
// CHECK: ret i32 34
EXPAND(by_copy, v, , )
// CHECK-LABEL: define {{.*}}i32 @by_reference()
// CHECK: ret i32 34
EXPAND(by_reference, &v, , )
// CHECK-LABEL: define {{.*}}i32 @default_copy()
// CHECK: ret i32 34
EXPAND(default_copy, =, , )
// CHECK-LABEL: define {{.*}}i32 @default_reference()
// CHECK: ret i32 34
EXPAND(default_reference, &, , )
// CHECK-LABEL: define {{.*}}i32 @generic_by_copy()
// CHECK: ret i32 34
EXPAND(generic_by_copy, v, auto, 0)
// CHECK-LABEL: define {{.*}}i32 @generic_default_reference()
// CHECK: ret i32 34
EXPAND(generic_default_reference, &, auto, 0)

// CHECK-LABEL: define {{.*}}i32 @expansion_variable()
// CHECK: ret i32 34
extern "C" int expansion_variable() {
  int r = 0;
  template for (constexpr int i : {3, 4}) {
    auto l = [=] { return get(i); };
    r = r * 10 + l();
  }
  return r;
}

// CHECK-LABEL: define {{.*}}i32 @declared_outside()
// CHECK: ret i32 34
extern "C" int declared_outside() {
  constexpr view v{3};
  int r = 0;
  template for (constexpr int i : {0, 1}) {
    auto l = [v](int j) { return get(v) + j; };
    r = r * 10 + l(i);
  }
  return r;
}

// CHECK-LABEL: define {{.*}}i32 @nested_lambdas()
// CHECK: ret i32 34
extern "C" int nested_lambdas() {
  int r = 0;
  template for (constexpr int i : {3, 4}) {
    constexpr view v{i};
    auto l = [=] { return [=] { return get(v); }(); };
    r = r * 10 + l();
  }
  return r;
}

template <int N> int in_function_template() {
  int r = 0;
  template for (constexpr int i : {1, 2}) {
    template for (constexpr int j : {i, i + N}) {
      constexpr view v{j};
      auto l = [v] { return get(v); };
      r = r * 10 + l();
    }
  }
  return r;
}
// CHECK-LABEL: define {{.*}}i32 @nested_expansions()
// CHECK: ret i32 1627
extern "C" int nested_expansions() { return in_function_template<5>(); }

// CHECK-LABEL: define {{.*}}i32 @in_generic_lambda()
// CHECK: ret i32 34
extern "C" int in_generic_lambda() {
  auto f = [](auto n) {
    int r = 0;
    template for (constexpr int i : {3, 4}) {
      constexpr view v{i};
      auto l = [&] { return get(v); };
      r = r * n + l();
    }
    return r;
  };
  return f(10);
}
