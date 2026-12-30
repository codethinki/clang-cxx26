// RUN: %clang_cc1 -std=c++20 -Wno-unused-value -triple x86_64-linux-gnu -emit-llvm %s -o - | FileCheck %s

struct P {
  consteval P() {}
};

struct A {
  A(int v) { this->data = new int(v); }
  ~A() { delete data; }
private:
  int *data;
};

void foo() {
  for (;A(1), P(), false;);
  // CHECK: foo
  // CHECK: for.cond:
  // CHECK: call void @_ZN1AC1Ei
  // CHECK: call void @_ZN1AD1Ev
  // CHECK: for.body
}

struct Value {
  Value();
  ~Value();
  int get() const;
};

struct Position {
  consteval Position(int) {}
};

int use(int, Position);
void behind();

// The initializer of an init-capture ends with the full-expression of the
// lambda, also if it has several immediate invocations.
void init_capture() {
  auto l = [a = use(use(Value().get(), 1), 2)] { return a; };
  behind();
  // CHECK-LABEL: define {{.*}} @_Z12init_capturev
  // CHECK: call void @_ZN5ValueC1Ev
  // CHECK: call {{.*}} @_ZNK5Value3getEv
  // CHECK: call void @_ZN5ValueD1Ev
  // CHECK: call void @_Z6behindv
  // CHECK-NOT: call void @_ZN5ValueD1Ev
  // CHECK: ret void
}

template <class T> void init_capture_in_template() {
  auto l = [a = use(use(T().get(), 1), 2), b = use(1, 2)] { return a + b; };
  behind();
  // CHECK-LABEL: define {{.*}} @_Z24init_capture_in_templateI5ValueEvv
  // CHECK: call void @_ZN5ValueC1Ev
  // CHECK: call {{.*}} @_ZNK5Value3getEv
  // CHECK: call void @_ZN5ValueD1Ev
  // CHECK: call void @_Z6behindv
  // CHECK-NOT: call void @_ZN5ValueD1Ev
  // CHECK: ret void
}
template void init_capture_in_template<Value>();
