//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14

// <tuple>

// template <class F, class Tuple> constexpr decltype(auto) apply(F&& f, Tuple&& t);

// An unqualified call to a user's 'apply' finds std::apply by ADL when an
// argument has a template argument from namespace std. Forming the signature
// of std::apply for a type that is not tuple-like must not be a hard error
// (llvm/Support/CommandLine.h does this with cl::LocationClass<std::string>).

#include <string>
#include <tuple>

namespace user {
template <class T>
struct Loc {};

template <class O, class M>
constexpr int apply(O*, const M&) {
  return 1;
}

int test(int* p) { return apply(p, Loc<std::string>{}); }
int test_const(int* p) {
  const Loc<std::string> L{};
  return apply(p, L);
}
} // namespace user
