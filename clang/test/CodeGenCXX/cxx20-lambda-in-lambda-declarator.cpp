// RUN: %clang_cc1 -std=c++20 -triple x86_64-linux-gnu -emit-llvm %s -o - | FileCheck %s --check-prefixes=CHECK,ITANIUM
// RUN: %clang_cc1 -std=c++20 -triple x86_64-windows-msvc -emit-llvm %s -o - | FileCheck %s --check-prefixes=CHECK,MSVC

// A lambda in the declarator of another lambda belongs to the call operator of
// that lambda. It cannot be mangled before the type of the operator is known,
// but a deduced return type or a variable template needs an instantiation there.

template <class A, class F> constexpr decltype(auto) call(A a, F f) {
  return f(a);
}
template <class F> constexpr int variable = F{}(1);
template <int N> struct Int { int value; };

struct Callable {
  constexpr int operator()(int x) const { return x; }
};

int trailing_return_type(int n) {
  return [&]() -> decltype((call(n, [](int x) { return x; }))) { return 1; }();
}
// CHECK-LABEL: define {{.*}}trailing_return_type
// CHECK: call {{.*}}trailing_return_type

int exception_specification() {
  return []() noexcept(call(1, [](int x) { return x; }) == 1) { return 2; }();
}
// CHECK-LABEL: define {{.*}}exception_specification
// CHECK: call {{.*}}exception_specification

int variable_template() {
  return []() -> Int<variable<decltype([](int x) { return x; })>> {
    return {3};
  }().value;
}
// CHECK-LABEL: define {{.*}}variable_template
// CHECK: call {{.*}}variable_template

int nested() {
  return []() -> decltype([]() -> decltype(call(1, [](int x) { return x; })) {
           return 1;
         }()) { return 4; }();
}
// CHECK-LABEL: define {{.*}}nested
// CHECK: call {{.*}}nested

// The instantiation in the declarator is emitted if something else needs it.
int used_later() {
  return []() -> decltype(call(1, Callable{})) { return 5; }() +
         call(6, Callable{});
}
// CHECK-LABEL: define {{.*}}used_later
// ITANIUM: call {{.*}} @_Z4callIi8CallableEDcT_T0_(
// ITANIUM: define linkonce_odr {{.*}} @_Z4callIi8CallableEDcT_T0_(
// MSVC: call {{.*}} @"??$call@HUCallable@@@@YA?A?<decltype-auto>@@HUCallable@@@Z"(
// MSVC: define linkonce_odr {{.*}} @"??$call@HUCallable@@@@YA?A?<decltype-auto>@@HUCallable@@@Z"(

// The declarator of this lambda stays incomplete.
template <class T>
constexpr bool substitution_failure = requires {
  []() -> decltype(call(1L, Callable{}), call(1, [](int x) { return x; }),
                   typename T::type{}) { return {}; };
};
int use_substitution_failure() {
  return substitution_failure<int> + call(7L, Callable{});
}
// CHECK-LABEL: define {{.*}}use_substitution_failure
// ITANIUM: call {{.*}} @_Z4callIl8CallableEDcT_T0_(
// ITANIUM: define linkonce_odr {{.*}} @_Z4callIl8CallableEDcT_T0_(
// MSVC: call {{.*}} @"??$call@JUCallable@@@@YA?A?<decltype-auto>@@JUCallable@@@Z"(
// MSVC: define linkonce_odr {{.*}} @"??$call@JUCallable@@@@YA?A?<decltype-auto>@@JUCallable@@@Z"(

// The context of the inner lambda is a requires expression.
bool in_requires_expression() {
  return requires { []() { return call(1, [](int x) { return x; }); }; };
}
// CHECK-LABEL: define {{.*}}in_requires_expression
// CHECK: ret i1 true
