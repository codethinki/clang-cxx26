// -*- C++ -*-
//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef _LIBCPP_VCRUNTIME_TYPEINFO_H
#define _LIBCPP_VCRUNTIME_TYPEINFO_H

// This header shadows the one of the VCRuntime, for the reason that <vcruntime_exception.h> explains. type_info always
// comes from the VCRuntime; since C++26 std::bad_cast, std::bad_typeid and std::__non_rtti_object are defined here.

#include <vcruntime_exception.h>

#if !defined(_LIBCPP_HAS_NO_PRAGMA_SYSTEM_HEADER)
#  pragma GCC system_header
#endif

#if !_LIBCPP_HAS_CONSTEXPR_VCRUNTIME_EXCEPTIONS
#  include_next <vcruntime_typeinfo.h>
#else

// Without _HAS_EXCEPTIONS the header of the VCRuntime leaves out the exception types.
#  pragma push_macro("_HAS_EXCEPTIONS")
#  undef _HAS_EXCEPTIONS
#  define _HAS_EXCEPTIONS 0
#  include_next <vcruntime_typeinfo.h>
#  pragma pop_macro("_HAS_EXCEPTIONS")

#  pragma pack(push, _CRT_PACKING)

extern "C++" {
namespace std { // purposefully not using versioning namespace

_LIBCPP_DIAGNOSTIC_PUSH
_LIBCPP_CLANG_DIAGNOSTIC_IGNORED("-Wweak-vtables")

class bad_cast : public exception {
public:
  constexpr bad_cast() noexcept : exception("bad cast", 1) {}

  static constexpr bad_cast __construct_from_string_literal(const char* const __message) noexcept {
    return bad_cast(__message, 1);
  }

private:
  constexpr bad_cast(const char* const __message, int) noexcept : exception(__message, 1) {}
};

class bad_typeid : public exception {
public:
  constexpr bad_typeid() noexcept : exception("bad typeid", 1) {}

  static constexpr bad_typeid __construct_from_string_literal(const char* const __message) noexcept {
    return bad_typeid(__message, 1);
  }

private:
  friend class __non_rtti_object;

  constexpr bad_typeid(const char* const __message, int) noexcept : exception(__message, 1) {}
};

class __non_rtti_object : public bad_typeid {
public:
  static constexpr __non_rtti_object __construct_from_string_literal(const char* const __message) noexcept {
    return __non_rtti_object(__message, 1);
  }

private:
  constexpr __non_rtti_object(const char* const __message, int) noexcept : bad_typeid(__message, 1) {}
};

_LIBCPP_DIAGNOSTIC_POP

static_assert(sizeof(bad_cast) == sizeof(exception) && sizeof(bad_typeid) == sizeof(exception) &&
                  sizeof(__non_rtti_object) == sizeof(exception),
              "the exception types must have the layout of the VCRuntime");

} // namespace std
} // extern "C++"

#  pragma pack(pop)

#endif // !_LIBCPP_HAS_CONSTEXPR_VCRUNTIME_EXCEPTIONS

#endif // _LIBCPP_VCRUNTIME_TYPEINFO_H
