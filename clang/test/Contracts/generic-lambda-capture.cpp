// RUN: %clang_cc1 -std=c++26 -fsyntax-only -verify %s
// RUN: %clang_cc1 -std=c++26 -triple x86_64-linux-gnu -emit-llvm -DNO_ERRORS %s -o - | FileCheck %s
// RUN: %clang_cc1 -std=c++26 -triple x86_64-windows-msvc -emit-llvm -DNO_ERRORS %s -o /dev/null

// A generic lambda in a contract captures the parameters and the result of the
// function like any other lambda. Implicit captures were dropped before.

constexpr bool on_definition(int n) pre([&](auto x) { return x == n; }(1)) {
  return true;
}
static_assert(on_definition(1));

constexpr bool by_copy(int n) pre([=](auto x) { return x == n; }(1)) {
  return true;
}
static_assert(by_copy(1));

constexpr bool declared(int n) pre([&](auto x) { return x == n; }(1));
constexpr bool declared(int n) { return true; }
static_assert(declared(1));

constexpr int result(int const n) post(r: [&](auto x) { return x == r + n; }(2)) {
  return n;
}
static_assert(result(1) == 1);

constexpr int explicit_result(int n) post(r: [r](auto x) { return x == r; }(1)) {
  return n;
}
static_assert(explicit_result(1) == 1);

constexpr int const &reference(int const &n)
    post(r: [&](auto x) { return x == r && &r == &n; }(1)) {
  return n;
}
static_assert(reference(1) == 1);

constexpr bool nested(int n)
    pre([&](auto x) { return [&](auto y) { return x + y == n; }(1); }(2))
    pre([&](int x) { return [&](auto y) { return x + y == n; }(1); }(2))
    pre([&](auto x) { return [&](int y) { return x + y == n; }(1); }(2)) {
  return true;
}
static_assert(nested(3));

template <class T> constexpr T function_template(T const n)
    post(r: [&](auto x) { return x == r && x == n; }(1)) {
  return n;
}
static_assert(function_template(1) == 1);

template <class T> struct ClassTemplate {
  int m = 1;
  constexpr T f(T const n) const
      post(r: [&](auto x) { return x == r && n == m; }(1));
};
template <class T> constexpr T ClassTemplate<T>::f(T const n) const {
  return n;
}
static_assert(ClassTemplate<int>{}.f(1) == 1);

// The parameters belong to the translation unit while the contract is parsed.
namespace N {
constexpr bool in_namespace(int n) pre([&](int x) { return x == n; }(1))
    pre([&](auto x) { return x == n; }(1));
constexpr bool in_namespace(int n) { return true; }
static_assert(in_namespace(1));
} // namespace N

extern "C++" {
constexpr bool in_linkage_specification(int n)
    pre([&](int x) { return x == n; }(1))
    pre([&](auto x) { return x == n; }(1)) {
  return true;
}
}
static_assert(in_linkage_specification(1));

void local() {
  bool declared_first_in_function(int n) pre([&](int x) { return x == n; }(1));
}
bool declared_first_in_function(int n) { return true; }

#ifndef NO_ERRORS
constexpr bool violated(int n)
    pre([&](auto x) { return x == n; }(1)) { // expected-error {{contract failed during execution of constexpr function}}
  return true;
}
static_assert(violated(2)); // expected-error {{not an integral constant expression}} \
                            // expected-note {{in call to 'violated(2)'}}

bool no_capture(int n) // expected-note 2 {{'n' declared here}}
    pre([](auto x) { return x == n; }(1)); // expected-error 2 {{variable 'n' cannot be implicitly captured}} \
                                           // expected-note 2 {{lambda expression begins here}} \
                                           // expected-note 4 {{capture 'n' by}} \
                                           // expected-note 4 {{default capture by}} \
                                           // expected-note {{in instantiation of function template specialization}}
#endif

// The closure holds a reference to the parameter.
// CHECK-LABEL: define {{.*}} @_Z4emiti(
bool emit(int n) pre([&](auto x) { return x == n; }(1)) { return true; }
// CHECK: [[CAPTURE:%.*]] = getelementptr inbounds nuw %class.anon{{.*}}, ptr %{{.*}}, i32 0, i32 0
// CHECK-NEXT: store ptr %n.addr, ptr [[CAPTURE]]
