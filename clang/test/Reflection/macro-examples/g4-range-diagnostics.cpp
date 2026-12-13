// RUN: %clang -std=c++29 -nostdinc++ -isystem %S/../../../../libcxx/include -idirafter %S/../../../../build-libcxx/include/c++/v1 -fsyntax-only -fcxx-exceptions -Wmacro-located-diagnostics -Xclang -verify %s
// RUN: not %clang -std=c++29 -nostdinc++ -isystem %S/../../../../libcxx/include -idirafter %S/../../../../build-libcxx/include/c++/v1 -fsyntax-only -fcxx-exceptions -Wmacro-located-diagnostics -fdiagnostics-print-source-range-info %s 2>&1 | FileCheck %s

#include <__meta/token_locations.h>

using std::meta::token_sequence;
namespace mx = std::meta::__x;

__macro span3(token_sequence ts) {
  (void)mx::__error(ts[0], ts[2], "three tokens");
  (void)mx::__note(ts[0], ts[1], "two tokens");
  return ^^{ 1 };
}
__macro span1(token_sequence ts) {
  (void)mx::__error(ts[0], "one token");
  return ^^{ 1 };
}
__macro spanw(token_sequence ts) {
  (void)mx::__warning(ts[0], ts[2], "warned span");
  return ^^{ 1 };
}

int a = span3!(alpha + beta); // expected-error {{three tokens}} expected-note {{two tokens}}
int b = span1!(alpha + beta); // expected-error {{one token}}
int c = spanw!(alpha + beta); // expected-warning {{warned span}}
// CHECK: g4-range-diagnostics.cpp:23:16:{23:16-23:28}: error: three tokens
// CHECK: g4-range-diagnostics.cpp:23:16:{23:16-23:23}: note: two tokens
// CHECK: g4-range-diagnostics.cpp:24:16: error: one token
// CHECK: g4-range-diagnostics.cpp:25:16:{25:16-25:28}: warning: warned span
