// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++26 -O2 -emit-llvm -o - %s | FileCheck %s

// Nested expansion statements in the body of a generic lambda, which use a
// variable that the generic lambda captures. This crashed.

// CHECK-LABEL: define {{.*}} i32 @_Z3sumv(
// CHECK: ret i32 9
int sum() {
  int Sum = 0;
  auto Lambda = [&](auto) {
    template for (constexpr int K : {1, 2}) {
      template for (constexpr int J : {1, 2}) { Sum += K * J; }
    }
  };
  Lambda(0);
  return Sum;
}

// CHECK-LABEL: define {{.*}} i32 @_Z7lambdasv(
// CHECK: ret i32 45
int lambdas() {
  int Sum = 0;
  auto Lambda = [&](auto One) {
    template for (constexpr int K : {1, 2}) {
      template for (constexpr int J : {1, 2}) {
        Sum += [] { return K * J; }();
        Sum += [](auto X) { return X * K * J; }(1);
        Sum += [=] { return One * K * J; }();
        [&] { Sum += One * K * J; }();
        [&](auto X) { Sum += X * K * J; }(One);
      }
    }
  };
  Lambda(1);
  return Sum;
}
