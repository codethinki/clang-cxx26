// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++26 -fcxx-exceptions -fsyntax-only -verify %s
// RUN: %clang_cc1 -triple x86_64-unknown-linux-gnu -std=c++26 -fcxx-exceptions -fsyntax-only -verify -fexperimental-new-constant-interpreter -DNO_THROW %s

// The operands of vector builtins are evaluated as part of the enclosing
// evaluation: a live allocation does not make them fail, and an exception from
// an operand can be caught.

typedef signed char char4 __attribute__((ext_vector_type(4)));
typedef int int4 __attribute__((ext_vector_type(4)));

constexpr bool liveAllocation() {
  int *p = new int(1);
  int4 converted = __builtin_convertvector(char4(3), int4);
  int4 shuffled = __builtin_shufflevector(converted, int4(5), 0, 4, 1, 5);
  int4 sum = __builtin_elementwise_add_sat(converted, shuffled);
  bool ok = *p == 1 && converted[2] == 3 && shuffled[1] == 5 && sum[1] == 8;
  delete p;
  return ok;
}
static_assert(liveAllocation());

constexpr int leak() {
  new int(1); // expected-note {{allocation performed here was not deallocated}}
  return __builtin_convertvector(char4(3), int4)[0];
}
static_assert(leak() == 3); // expected-error {{static assertion expression is not an integral constant expression}}

// The builtin itself is the whole expression.
constexpr char4 leakInOperand() {
  new int(1); // expected-note {{allocation performed here was not deallocated}}
  return char4(3);
}
constexpr int4 v = __builtin_convertvector(leakInOperand(), int4); // expected-error {{constexpr variable 'v' must be initialized by a constant expression}}

#ifndef NO_THROW // The new interpreter does not evaluate throw yet.
constexpr char4 throws(int i) {
  if (i)
    throw i;
  return char4(3);
}
constexpr int caught() {
  try {
    return __builtin_convertvector(throws(7), int4)[0];
  } catch (int i) {
    return i;
  }
}
static_assert(caught() == 7);
#endif
