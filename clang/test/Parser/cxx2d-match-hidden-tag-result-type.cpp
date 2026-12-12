// RUN: %clang_cc1 -std=c++2d -fsyntax-only -verify %s

// A class name hidden by a function is recovered as if `struct` had been
// written. In a trailing return type, including the result type of a match
// expression, that recovery must only refer to the class: the following `{`
// is the body, not the start of a class definition. This used to reach
// "parser should not have allowed this" in Sema for a match expression.

enum class S { A, B };
struct C { S s; S status() const { return s; } };
void C(); // expected-note 3{{struct 'C' is hidden by a non-type declaration of 'C' here}}

auto selection(struct C result) {
  return match (result.status()) -> C { // expected-error {{must use 'struct' tag to refer to type 'C' in this scope}}
    case _ => result;
  };
}

auto function() -> C { // expected-error {{must use 'struct' tag to refer to type 'C' in this scope}}
  return {};
}

auto lambda = []() -> C { // expected-error {{must use 'struct' tag to refer to type 'C' in this scope}}
  return {};
};
