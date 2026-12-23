// RUN: %clang_cc1 -triple x86_64-pc-windows-msvc -std=c++26 -fcxx-exceptions -fexceptions -fcontract-evaluation-semantic=observe -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,MSVC
// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++26 -fcxx-exceptions -fexceptions -fcontract-evaluation-semantic=observe -emit-llvm -o - %s | FileCheck %s --check-prefixes=CHECK,ITANIUM

// The parameters are alive in the postconditions, the local variables are not
// ([dcl.contract.func]). That also holds if the function destroys its
// parameters itself: always with the Microsoft ABI, otherwise with trivial_abi.

struct [[clang::trivial_abi]] Param {
  Param();
  Param(const Param &);
  ~Param();
  int value() const;
};
struct Local { Local(); ~Local(); };

void body();
bool check(int);

// The end of the body.
// CHECK-LABEL: define {{.*}}falls_through
// CHECK:       {{(call|invoke)}} {{.*}}body
// CHECK:       {{(call|invoke)}} {{.*}}@{{.*}}Local{{.*}}(
// CHECK:       {{(call|invoke)}} {{.*}}value
// CHECK:       {{(call|invoke)}} {{.*}}check
// MSVC:        {{(call|invoke)}} {{.*}}"??1Param@@
// ITANIUM:     {{(call|invoke)}} {{.*}}@_ZN5ParamD1Ev
// CHECK:       ret void
void falls_through(const Param p) post(check(p.value())) {
  Local l;
  body();
}

// Several return statements share one evaluation, and the result is set.
// CHECK-LABEL: define {{.*}}returns
// CHECK:       store i32 1, ptr %[[RESULT:[a-z0-9.]+]]
// CHECK:       store i32 2, ptr %[[RESULT]]
// CHECK:       {{(call|invoke)}} {{.*}}value
// CHECK:       load i32, ptr %[[RESULT]]
// CHECK:       {{(call|invoke)}} {{.*}}check
// CHECK-NOT:   {{\?check@@|_Z5checki}}
// MSVC:        {{(call|invoke)}} {{.*}}"??1Param@@
// ITANIUM:     {{(call|invoke)}} {{.*}}@_ZN5ParamD1Ev
// CHECK:       ret i32
int returns(const Param p, bool b) post(r : check(p.value() + r)) {
  if (b)
    return 1;
  return 2;
}

// No postcondition on the way of an exception.
// CHECK-LABEL: define {{.*}}always_throws
// CHECK-NOT:   {{\?check@@|_Z5checki}}
// CHECK:       }
int always_throws(const Param p) post(check(p.value())) { throw 1; }

struct Member {
  Member(const Param p) post(check(p.value()));
  void f(const Param p) post(check(p.value()));
};

// CHECK-LABEL: define {{.*}}@{{"\?\?0Member@@|_ZN6MemberC2E}}
// CHECK:       {{(call|invoke)}} {{.*}}body
// CHECK:       {{(call|invoke)}} {{.*}}value
// CHECK:       {{(call|invoke)}} {{.*}}check
// MSVC:        {{(call|invoke)}} {{.*}}"??1Param@@
// ITANIUM:     {{(call|invoke)}} {{.*}}@_ZN5ParamD1Ev
Member::Member(const Param p) post(check(p.value())) { body(); }

// CHECK-LABEL: define {{.*}}@{{"\?f@Member@@|_ZN6Member1fE}}
// CHECK:       {{(call|invoke)}} {{.*}}body
// CHECK:       {{(call|invoke)}} {{.*}}value
// CHECK:       {{(call|invoke)}} {{.*}}check
// MSVC:        {{(call|invoke)}} {{.*}}"??1Param@@
// ITANIUM:     {{(call|invoke)}} {{.*}}@_ZN5ParamD1Ev
void Member::f(const Param p) post(check(p.value())) { body(); }
