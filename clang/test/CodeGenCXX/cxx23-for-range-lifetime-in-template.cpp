// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++23 -emit-llvm -o - %s | FileCheck %s

struct Range {
  ~Range();
  const int *begin() const;
  const int *end() const;
  const Range &self() const;
};
void use(int);

// The temporary is destroyed after the loop, not after its initializer.
// CHECK-LABEL: define {{.*}} @_Z4loopIiEvv(
// CHECK: call {{.*}} @_ZNK5Range4selfEv(
// CHECK-NOT: call void @_ZN5RangeD1Ev(
// CHECK: for.cond.cleanup:
// CHECK-NEXT: call void @_ZN5RangeD1Ev(
// CHECK-NOT: call void @_ZN5RangeD1Ev(
// CHECK: call void @_Z3usei(
// CHECK-NOT: call void @_ZN5RangeD1Ev(
// CHECK: ret void
template <class T> void loop() {
  for (int X : Range().self()) use(X);
}
template void loop<int>();
