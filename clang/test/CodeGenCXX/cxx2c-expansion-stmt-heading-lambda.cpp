// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++26 -emit-llvm -o - %s | FileCheck %s

// A lambda in the heading of an expansion statement is called once, and the
// statement is expanded. It was silently expanded zero times.

struct Aggregate {
  int A, B, C;
};
void use(int);

// A static variable of the init-statement is one of the function. Its mangling
// crashed, or it was a different variable in every translation unit.
// CHECK-DAG: @_ZZ16static_in_inlinevE1N = linkonce_odr global i32 5, comdat

// CHECK-LABEL: define {{.*}} @_Z11initializerv()
// CHECK: call {{.*}} @"_ZZ11initializervENK3$_0clEv"(
// CHECK-NOT: @"_ZZ11initializervENK3$_0clEv"(
// CHECK: call void @_Z3usei(
// CHECK: call void @_Z3usei(
// CHECK: call void @_Z3usei(
// CHECK-NOT: call
// CHECK: ret void
void initializer() {
  template for (int M : [] { return Aggregate{1, 2, 3}; }()) { use(M); }
}

// CHECK-LABEL: define {{.*}} @_Z14init_statementv()
// CHECK: call {{.*}} i32 @"_ZZ14init_statementvENK3$_0clIiEEDaT_"({{.*}}, i32 noundef 4)
// CHECK: call {{.*}} i32 @"_ZZ14init_statementvENK3$_0clIiEEDaT_"({{.*}}, i32 noundef 5)
// CHECK-NOT: call
// CHECK: ret void
void init_statement() {
  template for (auto F = [](auto X) { return X; }; constexpr int M : {4, 5}) {
    F(M);
  }
}

inline int static_in_inline() {
  int Sum = 0;
  template for (static int N = 5; constexpr int M : {1, 2}) { Sum += N++ * M; }
  return Sum;
}
int call() { return static_in_inline(); }
