// RUN: %clang -std=c++29 -nostdinc++ -isystem %S/../../../../libcxx/include -idirafter %S/../../../../build-libcxx/include/c++/v1 -fsyntax-only -fcxx-exceptions -Xclang -verify %s
// RUN: %clang -std=c++29 -nostdinc++ -isystem %S/../../../../libcxx/include -idirafter %S/../../../../build-libcxx/include/c++/v1 -fsyntax-only -fcxx-exceptions -Rmacro-role %s 2>&1 | FileCheck %s --implicit-check-not='remark: macro role'

// __role maps a token written inside a preprocessor macro argument (at any
// depth) to its spelled location and returns false when the token has no
// usable position. A token from a macro body has none, also when that macro
// is used inside a macro argument. The roles checked below are the only ones
// in the whole run.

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
#define X abc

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
static_assert(body == 2);

// An object-like macro used inside a macro argument: its token comes from the
// macro body, so no role (neither at the #define nor anywhere in between) and
// __role is false, for one token and for either end of a range.
int filler1 = 0;
constexpr int body_in_argument = ID(roled!(X));
static_assert(body_in_argument == 2);
int filler2 = 1;
constexpr int range_from_body = ID(roled2!(X cd));
static_assert(range_from_body == 2);
constexpr int range_to_body = ID(roled2!(cd X));
static_assert(range_to_body == 2);
