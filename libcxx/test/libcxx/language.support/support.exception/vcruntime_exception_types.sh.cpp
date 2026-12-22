//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// REQUIRES: msvc
// UNSUPPORTED: c++03, no-exceptions, no-rtti, libcpp-no-vcruntime

// Since C++26 libc++ defines the exception types of the VCRuntime itself, with constexpr members. A translation unit
// that uses the definitions of the VCRuntime (C++17 here) has to agree with it on every one of them, in both link
// orders, because the linker keeps the inline functions of the first object. The constructors of <stdexcept> that take a
// string must not collide with a definition in the library either.

// RUN: %{cxx} %s %{flags} %{compile_flags} -c -o %t.main.o
// RUN: %{cxx} %s %{flags} %{compile_flags} -std=c++17 -DOTHER_TU -c -o %t.other.o
// RUN: %{cxx} %t.main.o %t.other.o %{flags} %{link_flags} -o %t.1.exe
// RUN: %{exec} %t.1.exe
// RUN: %{cxx} %t.other.o %t.main.o %{flags} %{link_flags} -o %t.2.exe
// RUN: %{exec} %t.2.exe

#include <vcruntime_typeinfo.h> // first: a program can include the headers of the VCRuntime before those of libc++

#include <cassert>
#include <cstddef>
#include <cstring>
#include <exception>
#include <new>
#include <stdexcept>
#include <string>
#include <typeinfo>

struct Sizes {
  std::size_t size[8];
};

#define SIZES                                                                                                          \
  {                                                                                                                    \
    {                                                                                                                  \
      sizeof(std::exception), sizeof(std::bad_exception), sizeof(std::bad_alloc), sizeof(std::bad_array_new_length),   \
          sizeof(std::bad_cast), sizeof(std::bad_typeid), sizeof(std::logic_error), sizeof(std::runtime_error)         \
    }                                                                                                                  \
  }

// The object is created in one translation unit; the other copies it, assigns it, reads it and destroys it.
template <class E>
bool use(const std::exception& e, const char* what) {
  const E* p = dynamic_cast<const E*>(&e);
  if (!p)
    return false;
  E copy(*p);
  copy    = *p;
  E& self = copy;
  copy    = self;
  return std::strcmp(p->what(), what) == 0 && std::strcmp(copy.what(), what) == 0;
}

template <class E>
bool catches(void (*f)(), const char* what) {
  try {
    f();
  } catch (const std::exception& e) {
    return use<E>(e, what);
  }
  return false;
}

#ifdef OTHER_TU

Sizes other_sizes() { return SIZES; }
void throw_runtime_error() { throw std::runtime_error(std::string("other")); }
void throw_out_of_range() { throw std::out_of_range("other"); }
void throw_bad_alloc() { throw std::bad_alloc(); }
void throw_bad_typeid() { throw std::bad_typeid(); }
bool catches_length_error(void (*f)()) { return catches<std::length_error>(f, "main"); }
bool catches_exception(void (*f)()) { return catches<std::exception>(f, "Unknown exception"); }
bool catches_bad_cast(void (*f)()) { return catches<std::bad_cast>(f, "bad cast"); }

#else

Sizes other_sizes();
void throw_runtime_error();
void throw_out_of_range();
void throw_bad_alloc();
void throw_bad_typeid();
bool catches_length_error(void (*)());
bool catches_exception(void (*)());
bool catches_bad_cast(void (*)());

struct Base {
  virtual ~Base() {}
};
struct Derived : Base {};

void runtime_bad_cast() {
  Base b;
  Base& r = b;
  (void)dynamic_cast<Derived&>(r);
}
Base* null_base = nullptr;
void runtime_bad_typeid() { (void)typeid(*null_base).name(); }

int main(int, char**) {
  Sizes mine   = SIZES;
  Sizes theirs = other_sizes();
  assert(std::memcmp(&mine, &theirs, sizeof(Sizes)) == 0);

  assert(catches<std::runtime_error>(throw_runtime_error, "other"));
  assert(catches<std::out_of_range>(throw_out_of_range, "other"));
  assert(catches<std::bad_alloc>(throw_bad_alloc, "bad allocation"));
  assert(catches<std::bad_typeid>(throw_bad_typeid, "bad typeid"));

  assert(catches_length_error([] { throw std::length_error(std::string("main")); }));
  assert(catches_exception([] { throw std::exception(); }));
  assert(catches_bad_cast([] { throw std::bad_cast(); }));

  // The VCRuntime creates these itself.
  bool caught = false;
  try {
    runtime_bad_cast();
  } catch (const std::bad_cast& e) {
    caught = use<std::bad_cast>(e, e.what()) && std::strlen(e.what()) != 0;
  }
  assert(caught);
  caught = false;
  try {
    runtime_bad_typeid();
  } catch (const std::bad_typeid& e) {
    caught = use<std::bad_typeid>(e, e.what()) && std::strlen(e.what()) != 0;
  }
  assert(caught);

  return 0;
}

#endif
