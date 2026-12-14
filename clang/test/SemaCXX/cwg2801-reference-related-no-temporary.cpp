// RUN: %clang_cc1 -std=c++17 -fsyntax-only -verify %s
// RUN: %clang_cc1 -std=c++26 -fsyntax-only -verify %s

// [dcl.init.ref]p5.4: otherwise, T1 shall not be reference-related to T2. 'const int *' and
// 'int *' are reference-related but not reference-compatible, so no temporary is created
// (CWG2801).

void f() {
  int *p = nullptr;
  const int *&&r = static_cast<int *&&>(p); // expected-error {{binding reference of type 'const int *' to value of type 'int *' not permitted due to incompatible qualifiers}}
  int *const &ok = p;
  const int *const &ok2 = p; // direct binding after a qualification conversion
  const int *q = p;
  const int *const &ok3 = q;
}

void g(const int *&&); // expected-note {{candidate function not viable: no known conversion from 'int *' to 'const int *&&' for 1st argument}}
void h() {
  int *p = nullptr;
  g(static_cast<int *&&>(p)); // expected-error {{no matching function}}
}

// [dcl.init.ref]p5.4.1: the result of a conversion function direct-initializes
// the reference, so the rule applies to it too. Overload resolution must agree
// with initialization: a candidate that initialization would reject is not
// viable, and an overload set like llvm::DenseMap::operator[]
// (const Key &, Key &&) picks the 'const &' overload.
namespace conversion_function {
struct V {};
struct H {
  operator V *() const; // expected-note {{candidate function}}
};
void one(const V *&&); // expected-note {{candidate function not viable: no known conversion from 'const H' to 'const V *&&' for 1st argument}}
int two(const V *const &);
long two(const V *&&);

void test(const H &h) {
  const V *&&r = h; // expected-error {{no viable conversion from 'const H' to 'const V *'}}
  const V *const &ok = h;
  one(h); // expected-error {{no matching function for call to 'one'}}
  static_assert(__is_same(decltype(two(h)), int), "");
}
} // namespace conversion_function
