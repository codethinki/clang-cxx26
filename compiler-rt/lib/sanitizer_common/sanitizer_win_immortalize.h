//===-- sanitizer_win_immortalize.h ---------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// This file is shared between AddressSanitizer, and interception.
//
// Windows-specific thread-safe and pre-CRT global initialization safe
// infrastructure to create an object whose destructor is never called.
//===----------------------------------------------------------------------===//
#if SANITIZER_WINDOWS
#  pragma once
// Requires including sanitizer_placement_new.h (which is not allowed to be
// included in headers).

#  include "sanitizer_win_defs.h"
// These types are required to satisfy XFG which requires that the names of the
// types for indirect calls to be correct as well as the name of the original
// type for any typedefs.

// TODO: There must be a better way to do this
#  ifndef _WINDOWS_
typedef void* PVOID;
typedef int BOOL;
typedef union _RTL_RUN_ONCE {
  PVOID ptr;
} INIT_ONCE, *PINIT_ONCE;

extern "C" {
__declspec(dllimport) int WINAPI InitOnceExecuteOnce(
    PINIT_ONCE, BOOL(WINAPI*)(PINIT_ONCE, PVOID, PVOID*), void*, void*);
}
#  endif

namespace __sanitizer {
// InitOnceExecuteOnce takes an extern "C" callback. A function template cannot
// have C language linkage, so one C-linkage trampoline dispatches to a
// per-type construction function passed through the Parameter argument.
struct immortalize_ctx {
  void (*construct)(void* storage, void* arg);
  void* storage;
  void* arg;
};

template <class Ty>
void immortalize_construct(void* storage, void*) {
  // Ty must provide a placement new operator
  new (storage) Ty();
}

template <class Ty, typename Arg>
void immortalize_construct_arg(void* storage, void* arg) {
  // Ty must provide a placement new operator
  new (storage) Ty(*static_cast<Arg*>(arg));
}
}  // namespace __sanitizer

extern "C" inline BOOL WINAPI __sanitizer_immortalize_trampoline(
    PINIT_ONCE, PVOID param, PVOID*) noexcept {
  auto* ctx = static_cast<__sanitizer::immortalize_ctx*>(param);
  ctx->construct(ctx->storage, ctx->arg);
  return 1;
}

namespace __sanitizer {
template <class Ty>
Ty& immortalize() {  // return a reference to an object that will live forever
  static INIT_ONCE flag;
  alignas(Ty) static unsigned char storage[sizeof(Ty)];
  immortalize_ctx ctx{immortalize_construct<Ty>, &storage, nullptr};
  InitOnceExecuteOnce(&flag, __sanitizer_immortalize_trampoline, &ctx, nullptr);
  return reinterpret_cast<Ty&>(storage);
}

template <class Ty, typename Arg>
Ty& immortalize(
    Arg arg) {  // return a reference to an object that will live forever
  static INIT_ONCE flag;
  alignas(Ty) static unsigned char storage[sizeof(Ty)];
  immortalize_ctx ctx{immortalize_construct_arg<Ty, Arg>, &storage, &arg};
  InitOnceExecuteOnce(&flag, __sanitizer_immortalize_trampoline, &ctx, nullptr);
  return reinterpret_cast<Ty&>(storage);
}
}  // namespace __sanitizer
#endif  // SANITIZER_WINDOWS
