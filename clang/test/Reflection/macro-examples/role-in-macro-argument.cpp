// RUN: %clang -std=c++29 -nostdinc++ -isystem %S/../../../../libcxx/include -idirafter %S/../../../../build-libcxx/include/c++/v1 -fsyntax-only -fcxx-exceptions -Xclang -verify %s
// RUN: %clang -std=c++29 -nostdinc++ -isystem %S/../../../../libcxx/include -idirafter %S/../../../../build-libcxx/include/c++/v1 -fsyntax-only -fcxx-exceptions -Rmacro-role %s 2>&1 | FileCheck %s

// __role maps a token that came through a preprocessor macro argument to its
// spelled location and returns false when the token has no usable position.

// expected-no-diagnostics

#include <__meta/token_locations.h>

using std::meta::token_sequence;
namespace mx = std::meta::__x;

// 1 when the role was recorded, 2 when __role returned false.
__macro roled(token_sequence ts) {
  return mx::__role(ts[0], mx::__semantic_token_kind::type) ? ^^{ 1 } : ^^{ 2 };
}
__macro roled2(token_sequence ts) {
  return mx::__role(ts[0], ts[1], mx::__semantic_token_kind::type) ? ^^{ 1 } : ^^{ 2 };
}
#define ID(x) (x)
#define M roled!(abc)

constexpr int plain = roled!(abc);
// CHECK: role-in-macro-argument.cpp:[[@LINE-1]]:30: remark: macro role kind=13
static_assert(plain == 1);

constexpr int wrapped = ID(roled!(abc));
// CHECK: role-in-macro-argument.cpp:[[@LINE-1]]:35: remark: macro role kind=13
static_assert(wrapped == 1);

constexpr int nested = ID(ID(roled!(abc)));
// CHECK: role-in-macro-argument.cpp:[[@LINE-1]]:37: remark: macro role kind=13
static_assert(nested == 1);

constexpr int range = ID(roled2!(ab cd));
// CHECK: role-in-macro-argument.cpp:[[@LINE-1]]:34: remark: macro role kind=13
// CHECK: role-in-macro-argument.cpp:[[@LINE-2]]:37: remark: macro role kind=13
static_assert(range == 1);

// A macro body expansion has no usable position: no role, __role is false.
constexpr int body = M;
// CHECK-NOT: role-in-macro-argument.cpp:[[@LINE-1]]
static_assert(body == 2);
