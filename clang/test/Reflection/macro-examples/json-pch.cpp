// RUN: %clang -std=c++29 -nostdinc++ -isystem %S/../../../../libcxx/include -idirafter %S/../../../../build-libcxx/include/c++/v1 -I %S/../../../../cxx26/examples/macros/include -x c++-header -o %t.pch %s
// RUN: %clang -std=c++29 -nostdinc++ -isystem %S/../../../../libcxx/include -idirafter %S/../../../../build-libcxx/include/c++/v1 -I %S/../../../../cxx26/examples/macros/include -DMAIN -include-pch %t.pch -fsyntax-only -Wmacro-located-diagnostics -Xclang -verify %s

// json! across a precompiled header: the header part defines config() with a
// json! invocation; the main part, compiled against the PCH, invokes json!
// again (the macro itself comes from the PCH) and uses config().

#ifndef MAIN

#include <json.h>

inline auto config() { return json!({"port": 8080}); }

#else

auto dup = json!({"a": 1, "a": 2}); // expected-error {{duplicate key "a"}} expected-note {{first defined here}}

int port() { return config().port; }

#endif
