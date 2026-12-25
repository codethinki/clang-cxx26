// RUN: %clang_cc1 -triple x86_64-pc-windows-msvc -compiler-rt-builtins=clang_rt.builtins-x86_64.lib -emit-llvm -o - %s | FileCheck %s
// RUN: %clang_cc1 -triple x86_64-pc-linux-gnu -compiler-rt-builtins=clang_rt.builtins-x86_64.lib -emit-llvm -o - %s | FileCheck %s --check-prefix=NONE
// RUN: %clang_cc1 -triple x86_64-pc-windows-msvc -emit-llvm -o - %s | FileCheck %s --check-prefix=NONE

// CHECK: !llvm.compiler_rt.linker.options = !{![[OPTION:[0-9]+]]}
// CHECK: ![[OPTION]] = !{!"/DEFAULTLIB:clang_rt.builtins-x86_64.lib"}
// NONE-NOT: compiler_rt

__int128 divide(__int128 a, __int128 b) { return a / b; }
