// RUN: %clang_cc1 -triple x86_64-pc-windows-msvc -std=c++26 -emit-llvm -o - %s | FileCheck %s

// Concepts and variable templates as template arguments (P2841R7). MSVC has no
// mangling for them yet; they are mangled like alias templates.

namespace N {
template <class T> concept Small = sizeof(T) < 8;
template <class T> concept Large = !Small<T>;
template <class T> constexpr int size = sizeof(T);
namespace Inner {
template <class T> constexpr bool flag = true;
}
} // namespace N

template <template <class> concept C> bool satisfied() { return C<int>; }
template <template <class> auto V> int value() { return V<int>; }
template <template <class> concept C> struct holder { void f() {} };

void use() {
  // CHECK-DAG: define {{.*}} @"??$satisfied@$$YSmall@N@@@@YA_NXZ"()
  satisfied<N::Small>();
  // CHECK-DAG: define {{.*}} @"??$satisfied@$$YLarge@N@@@@YA_NXZ"()
  satisfied<N::Large>();
  // CHECK-DAG: define {{.*}} @"??$value@$$Ysize@N@@@@YAHXZ"()
  value<N::size>();
  // CHECK-DAG: define {{.*}} @"??$value@$$Yflag@Inner@N@@@@YAHXZ"()
  value<N::Inner::flag>();
  // CHECK-DAG: define {{.*}} @"?f@?$holder@$$YSmall@N@@@@QEAAXXZ"(
  holder<N::Small>().f();
}
