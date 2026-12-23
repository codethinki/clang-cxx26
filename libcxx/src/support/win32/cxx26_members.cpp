//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// A program that uses the DLL imports every member function of an exported class
// that is not a template, also the inline ones. The library is built as C++23, so
// the DLL would not have the members that these classes only have since C++26.
// Compiling the class definitions in the C++26 mode exports them:
//
// - std::filesystem::path::display_string() and its relatives
// - std::locale::encoding()

#include <__config>

#if _LIBCPP_STD_VER < 26
#  error This file has to be compiled in the C++26 mode, otherwise it does nothing.
#endif

#include <filesystem>
#include <locale>
