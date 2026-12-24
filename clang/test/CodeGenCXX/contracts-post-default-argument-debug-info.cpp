// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++26 -debug-info-kind=limited -emit-llvm -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple x86_64-pc-windows-msvc -std=c++26 -gcodeview -debug-info-kind=limited -emit-llvm -o - %s | FileCheck %s

// The debug info is off while a postcondition is emitted: the scopes of the
// function are closed already. A default argument in the postcondition used to
// turn it on again, which crashed.

bool ok(int x, int least = 0, int most = 10);
int least(int x = 1);
bool nested(int x, int y = least());

// CHECK-LABEL: define {{.*}}next
// CHECK: call {{.*}}ok{{.*}}(i32 {{.*}}, i32 {{.*}}0, i32 {{.*}}10)
// CHECK: ret i32
int next(const int n) post(r : ok(r)) { return n + 1; }

// CHECK-LABEL: define {{.*}}twice
// CHECK: call {{.*}}least{{.*}}(i32 {{.*}}1)
// CHECK: call {{.*}}nested{{.*}}
// CHECK: ret i32
int twice(const int n) post(r : nested(r)) post(ok(n)) { return 2 * n; }

struct S {
  int i;
  ~S();
};
// CHECK-LABEL: define {{.*}}parameter
// CHECK: call {{.*}}ok{{.*}}(i32 {{.*}}, i32 {{.*}}0, i32 {{.*}}10)
int parameter(const S s) post(r : ok(s.i + r)) { return s.i; }
