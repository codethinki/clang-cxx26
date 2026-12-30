// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++26 -emit-llvm -o - %s | FileCheck %s

struct Element {
  int Value;
  Element(const Element &);
  ~Element();
};
struct Aggregate {
  Element A, B;
};
Aggregate make();
void use(const Element &);

// An lvalue is not copied, only its elements.
// CHECK-LABEL: define {{.*}} @_Z6lvalueR9Aggregate(
// CHECK-NOT: {{ call }}
// CHECK: call void @_ZN7ElementC1ERKS_(
// CHECK-NOT: call void @_ZN7ElementC1ERKS_(
// CHECK: call void @_ZN7ElementC1ERKS_(
// CHECK-NOT: call void @_ZN7ElementC1ERKS_(
// CHECK: ret void
void lvalue(Aggregate &Range) {
  template for (auto X : Range) { use(X); }
}

// A temporary is destroyed after the statement.
// CHECK-LABEL: define {{.*}} @_Z9temporaryv(
// CHECK: call void @_Z4makev(
// CHECK: call void @_Z3useRK7Element(
// CHECK: call void @_Z3useRK7Element(
// CHECK: call void @_ZN9AggregateD1Ev(
// CHECK-NOT: {{ call }}
// CHECK: ret void
void temporary() {
  template for (const auto &X : make()) { use(X); }
}

namespace std {
template <class> struct tuple_size;
template <decltype(sizeof(0)), class> struct tuple_element;
} // namespace std
struct TupleLike {
  template <int I> int get() { return I; }
};
template <> struct std::tuple_size<TupleLike> { static constexpr int value = 2; };
template <decltype(sizeof(0)) I> struct std::tuple_element<I, TupleLike> {
  using type = int;
};

// get<I>() is called once for each element, and instantiated.
// CHECK-LABEL: define {{.*}} @_Z9tupleLikeR9TupleLike(
// CHECK: call {{.*}} i32 @_ZN9TupleLike3getILi0EEEiv(
// CHECK: call {{.*}} i32 @_ZN9TupleLike3getILi1EEEiv(
// CHECK-NOT: {{ call }}
// CHECK: ret i32
// CHECK: define linkonce_odr {{.*}} i32 @_ZN9TupleLike3getILi0EEEiv(
// CHECK: define linkonce_odr {{.*}} i32 @_ZN9TupleLike3getILi1EEEiv(
int tupleLike(TupleLike &Range) {
  int Sum = 0;
  template for (auto X : Range) { Sum += X; }
  return Sum;
}
