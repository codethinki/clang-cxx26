; The object file requests the library of compiler-rt only if it uses one of its
; functions.

; RUN: rm -rf %t && split-file %s %t
; RUN: cat %t/divide.ll %t/options.ll | llc -mtriple=x86_64-pc-windows-msvc | FileCheck %s
; RUN: cat %t/half.ll %t/options.ll | llc -mtriple=x86_64-pc-windows-msvc | FileCheck %s --check-prefixes=CHECK,FLOAT16
; RUN: cat %t/call.ll %t/options.ll | llc -mtriple=x86_64-pc-windows-msvc | FileCheck %s
; RUN: cat %t/call.ll %t/options.ll | llc -mtriple=i686-pc-windows-msvc | FileCheck %s
; RUN: cat %t/multiply.ll %t/options.ll | llc -mtriple=x86_64-pc-windows-msvc | FileCheck %s --check-prefix=NONE
; RUN: cat %t/define.ll %t/options.ll | llc -mtriple=x86_64-pc-windows-msvc | FileCheck %s --check-prefix=NONE
; RUN: cat %t/divide.ll %t/options.ll | llc -mtriple=x86_64-pc-linux-gnu | FileCheck %s --check-prefix=NONE
; RUN: llc < %t/divide.ll -mtriple=x86_64-pc-windows-msvc | FileCheck %s --check-prefix=NONE

; RUN: cat %t/divide.ll %t/options.ll | llc -mtriple=x86_64-pc-windows-msvc -filetype=obj | llvm-readobj --coff-directives - | FileCheck %s --check-prefix=OBJ

; CHECK:      .section .drectve,"yni"
; CHECK-NEXT: .ascii " /DEFAULTLIB:builtins.lib"
; CHECK-NOT:  DEFAULTLIB
; The library of Visual Studio with this name has other functions for half.
; FLOAT16:    .ascii " /INCLUDE:__truncsfbf2"
; CHECK-NOT:  INCLUDE
; NONE-NOT:   DEFAULTLIB
; OBJ:        Directive(s): /DEFAULTLIB:builtins.lib{{$}}

;--- options.ll
!llvm.compiler_rt.linker.options = !{!0, !1}
!0 = !{!"/DEFAULTLIB:builtins.lib"}
!1 = !{!"/DEFAULTLIB:builtins.lib"}

;--- divide.ll
define i128 @divide(i128 %a, i128 %b) {
  %r = sdiv i128 %a, %b
  ret i128 %r
}

;--- half.ll
define half @truncate(float %a) {
  %r = fptrunc float %a to half
  ret half %r
}

;--- call.ll
declare void @__cpu_indicator_init()
define void @call() {
  call void @__cpu_indicator_init()
  ret void
}

;--- multiply.ll
define i128 @multiply(i128 %a, i128 %b) {
  %r = mul i128 %a, %b
  ret i128 %r
}

;--- define.ll
define void @__cpu_indicator_init() {
  ret void
}
define void @call() {
  call void @__cpu_indicator_init()
  ret void
}
