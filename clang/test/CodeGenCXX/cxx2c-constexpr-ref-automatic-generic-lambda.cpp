// RUN: %clang_cc1 -std=c++26 -triple x86_64-unknown-linux-gnu -O2 -emit-llvm -o - %s | FileCheck %s

// The lambdas refer to the objects of the enclosing function through their
// captures (P2686R5): the calls below only fold to the right value if they do.

// CHECK-LABEL: define{{.*}} i32 @_Z17generic_referencei(
// CHECK: %[[SUM:.*]] = add {{.*}}i32 %{{.*}}, 7
// CHECK-NEXT: ret i32 %[[SUM]]
int generic_reference(int n) {
  int x = n;
  auto &r = x;
  auto f = [&](auto t) { return [&, t](auto u) { r += t + u; }; };
  f(3)(4);
  return x;
}

// CHECK-LABEL: define{{.*}} i32 @_Z17expansion_pointerii(
// CHECK: %[[SUM:.*]] = add {{.*}}i32 %{{[xy]}}, %{{[xy]}}
// CHECK-NEXT: ret i32 %[[SUM]]
int expansion_pointer(int x, int y) {
  int a = x, b = y, sum = 0;
  template for (constexpr int *p : {&a, &b}) {
    auto f = [&] { sum += *p; };
    f();
  }
  return sum;
}

// CHECK-LABEL: define{{.*}} i32 @_Z25expansion_pointer_by_copyii(
// CHECK: %[[SUM:.*]] = add {{.*}}i32 %{{[xy]}}, %{{[xy]}}
// CHECK-NEXT: ret i32 %[[SUM]]
int expansion_pointer_by_copy(int x, int y) {
  int a = x, b = y, sum = 0;
  template for (constexpr int *p : {&a, &b}) {
    auto f = [=] { return *p; };
    sum += f();
  }
  return sum;
}
