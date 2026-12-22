// -*- C++ -*-
//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef _LIBCPP_VCRUNTIME_EXCEPTION_H
#define _LIBCPP_VCRUNTIME_EXCEPTION_H

// This header shadows the one of the VCRuntime, which defines std::exception, std::bad_exception, std::bad_alloc and
// std::bad_array_new_length. None of their members is constexpr there, so none of these types, nor any type derived
// from them, could be thrown in constant evaluation (P3378R2).
//
// Since C++26 the types are defined here instead, with constexpr members. They are the same types to the linker and at
// run time: the layout, the virtual functions, the mangled names and what the members do have to stay those of the
// VCRuntime, because it throws and copies such objects, and because other translation units use its definitions.
//
// Before C++26, or without _LIBCPP_ABI_VCRUNTIME, this is only the header of the VCRuntime.

#if defined(__cplusplus) && __cplusplus >= 201103L
#  include <__config>
#endif

#if !defined(_LIBCPP_HAS_NO_PRAGMA_SYSTEM_HEADER)
#  pragma GCC system_header
#endif

#if defined(__cplusplus) && defined(_LIBCPP_ABI_VCRUNTIME) && _LIBCPP_STD_VER >= 26
#  include <vcruntime.h> // _HAS_EXCEPTIONS, _VCRTIMP
#  if _HAS_EXCEPTIONS
#    define _LIBCPP_HAS_CONSTEXPR_VCRUNTIME_EXCEPTIONS 1
#  endif
#endif

#ifndef _LIBCPP_HAS_CONSTEXPR_VCRUNTIME_EXCEPTIONS
#  define _LIBCPP_HAS_CONSTEXPR_VCRUNTIME_EXCEPTIONS 0
#endif

#if !_LIBCPP_HAS_CONSTEXPR_VCRUNTIME_EXCEPTIONS
#  include_next <vcruntime_exception.h>
#else

#  include <eh.h> // the header of the VCRuntime provides it too

_LIBCPP_PUSH_MACROS
#  include <__undef_macros>

#  pragma pack(push, _CRT_PACKING)

extern "C" {

struct __std_exception_data {
  const char* _What;
  bool _DoFree;
};

_VCRTIMP void __cdecl __std_exception_copy(const __std_exception_data* __from, __std_exception_data* __to);
_VCRTIMP void __cdecl __std_exception_destroy(__std_exception_data* __data);

} // extern "C"

extern "C++" {
namespace std { // purposefully not using versioning namespace

_LIBCPP_DIAGNOSTIC_PUSH
_LIBCPP_CLANG_DIAGNOSTIC_IGNORED("-Wweak-vtables")

class exception {
public:
  constexpr exception() noexcept : __data_() {}

  constexpr explicit exception(const char* const __message) noexcept : __data_() {
    __std_exception_data __init = {__message, true};
    __copy(__init);
  }

  // Keeps the pointer: the message has to be a string literal.
  constexpr exception(const char* const __message, int) noexcept : __data_() { __data_._What = __message; }

  constexpr exception(const exception& __other) noexcept : __data_() { __copy(__other.__data_); }

  constexpr exception& operator=(const exception& __other) noexcept {
    if (this != &__other) {
      __destroy();
      __copy(__other.__data_);
    }
    return *this;
  }

  constexpr virtual ~exception() noexcept { __destroy(); }

  // Not noexcept, as in the VCRuntime: an override without noexcept is valid there.
  [[nodiscard]] constexpr virtual const char* what() const {
    return __data_._What ? __data_._What : "Unknown exception";
  }

private:
  // In constant evaluation these two do what the functions of the VCRuntime do. __data_ is empty before __copy.
  _LIBCPP_HIDE_FROM_ABI constexpr void __copy(const __std_exception_data& __from) noexcept {
    if consteval {
      if (!__from._DoFree || !__from._What) {
        __data_._What = __from._What;
        return;
      }
      size_t __size  = __builtin_strlen(__from._What) + 1;
      char* __buffer = new char[__size];
      for (size_t __i = 0; __i != __size; ++__i)
        __buffer[__i] = __from._What[__i];
      __data_._What   = __buffer;
      __data_._DoFree = true;
    } else {
      ::__std_exception_copy(&__from, &__data_);
    }
  }

  _LIBCPP_HIDE_FROM_ABI constexpr void __destroy() noexcept {
    if consteval {
      if (__data_._DoFree)
        delete[] __data_._What;
      __data_ = __std_exception_data();
    } else {
      ::__std_exception_destroy(&__data_);
    }
  }

  __std_exception_data __data_;
};

class bad_exception : public exception {
public:
  constexpr bad_exception() noexcept : exception("bad exception", 1) {}
};

class bad_array_new_length;

class bad_alloc : public exception {
public:
  constexpr bad_alloc() noexcept : exception("bad allocation", 1) {}

private:
  friend bad_array_new_length;

  constexpr bad_alloc(const char* const __message) noexcept : exception(__message, 1) {}
};

class bad_array_new_length : public bad_alloc {
public:
  constexpr bad_array_new_length() noexcept : bad_alloc("bad array new length") {}
};

_LIBCPP_DIAGNOSTIC_POP

static_assert(sizeof(__std_exception_data) == 2 * sizeof(void*) && sizeof(exception) == 3 * sizeof(void*) &&
                  sizeof(bad_exception) == sizeof(exception) && sizeof(bad_alloc) == sizeof(exception) &&
                  sizeof(bad_array_new_length) == sizeof(exception),
              "the exception types must have the layout of the VCRuntime");

} // namespace std
} // extern "C++"

#  pragma pack(pop)

_LIBCPP_POP_MACROS

#endif // !_LIBCPP_HAS_CONSTEXPR_VCRUNTIME_EXCEPTIONS

#endif // _LIBCPP_VCRUNTIME_EXCEPTION_H
