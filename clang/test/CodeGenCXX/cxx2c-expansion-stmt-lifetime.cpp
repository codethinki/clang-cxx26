// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++26 -emit-llvm -o - %s | FileCheck %s

struct Value {
  Value(int);
  ~Value();
};
struct References {
  const Value &A, &B;
};
References refer(const Value &, const Value &);
struct Iterable {
  static constexpr int Values[1]{7};
  constexpr const int *begin() const { return Values; }
  constexpr const int *end() const { return Values + 1; }
  ~Iterable();
};
const Iterable &reference(const Iterable &);
Iterable object(const Value &);
void use(const Value &);
void use(int);

// The structured bindings are a reference.
// CHECK-LABEL: define {{.*}} @_Z13destructuringv(
// CHECK: call { ptr, ptr } @_Z5referRK5ValueS1_(
// CHECK-NOT: call void @_ZN5ValueD1Ev(
// CHECK: call void @_Z3useRK5Value(
// CHECK: call void @_Z3useRK5Value(
// CHECK: call void @_ZN5ValueD1Ev(
// CHECK: call void @_ZN5ValueD1Ev(
// CHECK: ret void
void destructuring() {
  template for (const auto &X : refer(1, 2)) { use(X); }
}

// CHECK-LABEL: define {{.*}} @_Z15iteratingLvaluev(
// CHECK: call {{.*}} @_Z9referenceRK8Iterable(
// CHECK-NOT: call void @_ZN8IterableD1Ev(
// CHECK: call void @_Z3usei(
// CHECK: call void @_ZN8IterableD1Ev(
// CHECK: ret void
void iteratingLvalue() {
  template for (int X : reference(Iterable())) { use(X); }
}

// The range is an object, so the temporary for its initializer is not extended.
// CHECK-LABEL: define {{.*}} @_Z16iteratingPrvaluev(
// CHECK: call void @_Z6objectRK5Value(
// CHECK: call void @_ZN5ValueD1Ev(
// CHECK: call void @_Z3usei(
// CHECK: call void @_ZN8IterableD1Ev(
// CHECK: ret void
void iteratingPrvalue() {
  template for (int X : object(1)) { use(X); }
}
