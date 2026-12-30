// RUN: %clang_cc1 -std=c++26 -triple x86_64-windows-msvc -emit-llvm -o - %s | FileCheck %s

// Each expansion of an expansion statement is a distinct entity, so static
// locals and local classes in its body must get distinct names. The Microsoft
// ABI numbers the scopes of a function: 0x8000 and up are for the expansions.
// Both used the name of the pattern before, so the definition for the second
// expansion was dropped.

int init(int);
struct Call { int value; };
template <const Call &C> int read() { return C.value; }
template <class T> int id() { return sizeof(T); }

inline int f() {
  int total = 0;
  template for (constexpr int v : {1, 2}) {
    static constexpr Call call{v};
    struct S { int get() { return v; } };
    total += read<call>() + id<S>() + S().get();
  }
  // The number of this scope does not depend on the expansion statement.
  { struct S { int get() { return 3; } }; total += S().get(); }
  return total;
}
int a = f();

// CHECK-DAG: @"?call@?IAAA@??f@@YAHXZ@4UCall@@B" = linkonce_odr {{.*}} { i32 1 }
// CHECK-DAG: @"?call@?IAAC@??f@@YAHXZ@4UCall@@B" = linkonce_odr {{.*}} { i32 2 }
// CHECK-DAG: define linkonce_odr {{.*}} @"??$id@US@?IAAB@??f@@YAHXZ@@@YAHXZ"()
// CHECK-DAG: define linkonce_odr {{.*}} @"??$id@US@?IAAD@??f@@YAHXZ@@@YAHXZ"()
// CHECK-DAG: define linkonce_odr {{.*}} @"?get@S@?IAAB@??f@@YAHXZ@QEAAHXZ"(
// CHECK-DAG: define linkonce_odr {{.*}} @"?get@S@?IAAD@??f@@YAHXZ@QEAAHXZ"(
// CHECK-DAG: define linkonce_odr {{.*}} @"?get@S@?4??f@@YAHXZ@QEAAHXZ"(

// The guard variables are distinct as well, also from those of the static
// locals whose numbers are forwarded from the pattern.
template <class T> int g() {
  static int before = init(0);
  int total = before;
  template for (constexpr T v : {1, 2}) {
    static int local = init(v);
    total += local;
  }
  static int after = init(3);
  return total + after;
}
int b = g<int>();

// CHECK-DAG: @"?local@?IAAA@???$g@H@@YAHXZ@4HA" = linkonce_odr
// CHECK-DAG: @"?local@?IAAB@???$g@H@@YAHXZ@4HA" = linkonce_odr
// CHECK-DAG: @"?$TSS0@?1???$g@H@@YAHXZ@4HA" = linkonce_odr
// CHECK-DAG: @"?$TSS2@?IAAA@???$g@H@@YAHXZ@4HA" = linkonce_odr
// CHECK-DAG: @"?$TSS3@?IAAB@???$g@H@@YAHXZ@4HA" = linkonce_odr
// CHECK-DAG: @"?$TSS1@?3???$g@H@@YAHXZ@4HA" = linkonce_odr
