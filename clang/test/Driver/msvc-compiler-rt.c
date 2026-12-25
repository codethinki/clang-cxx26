// RUN: %clang --target=x86_64-pc-windows-msvc --rtlib=compiler-rt -### %s 2>&1 | FileCheck %s --check-prefix=MSVC-COMPILER-RT
// RUN: %clang --target=x86_64-pc-windows-msvc -fno-rtlib-defaultlib --rtlib=compiler-rt --rtlib=platform -### %s 2>&1 | FileCheck %s --check-prefix=MSVC-DEFAULT
// RUN: not %clang %s --target=x86_64-pc-windows-msvc --rtlib=libgcc 2>&1 | FileCheck %s --check-prefix=CHECK-ERROR

// MSVC-COMPILER-RT: "{{.*}}clang_rt.builtins{{.*}}"
// MSVC-DEFAULT-NOT: "{{.*}}clang_rt.builtins{{.*}}"
// CHECK-ERROR: unsupported runtime library 'libgcc' for platform 'MSVC'

// Without the option the object file requests the library if it needs it.
// RUN: %clang --target=x86_64-pc-windows-msvc -resource-dir=%S/Inputs/resource_dir -c -### %s 2>&1 | FileCheck %s --check-prefix=OBJECT
// RUN: %clang_cl --target=x86_64-pc-windows-msvc -resource-dir=%S/Inputs/resource_dir -c -### -- %s 2>&1 | FileCheck %s --check-prefix=OBJECT
// RUN: %clang --target=x86_64-pc-windows-msvc -resource-dir=%S/Inputs/resource_dir_with_per_target_subdir -c -### %s 2>&1 | FileCheck %s --check-prefix=PER-TARGET
// RUN: %clang --target=x86_64-pc-windows-msvc -resource-dir=%S/Inputs/resource_dir -flto=thin -c -### %s 2>&1 | FileCheck %s --check-prefix=LTO
// OBJECT: "-cc1"{{.*}} "-compiler-rt-builtins=clang_rt.builtins-x86_64.lib"
// PER-TARGET: "-cc1"{{.*}} "-compiler-rt-builtins=clang_rt.builtins.lib"
// LTO: "-cc1"{{.*}} "--dependent-lib=clang_rt.builtins-x86_64.lib"

// Not if this is switched off, or if there is no such library.
// RUN: %clang --target=x86_64-pc-windows-msvc -resource-dir=%S/Inputs/resource_dir -fno-rtlib-defaultlib -c -### %s 2>&1 | FileCheck %s --check-prefix=NONE
// RUN: %clang --target=x86_64-pc-windows-msvc -resource-dir=%S/Inputs/resource_dir -nostdlib -c -### %s 2>&1 | FileCheck %s --check-prefix=NONE
// RUN: %clang --target=x86_64-pc-windows-msvc -resource-dir=%S/Inputs -c -### %s 2>&1 | FileCheck %s --check-prefix=NONE
// RUN: %clang --target=x86_64-w64-windows-gnu -resource-dir=%S/Inputs/resource_dir -c -### %s 2>&1 | FileCheck %s --check-prefix=NONE
// NONE: "-cc1"
// NONE-NOT: {{-compiler-rt-builtins=|--dependent-lib=clang_rt}}

// Visual Studio has a library with the same name, without the 128-bit functions.
// RUN: %clang_cl --target=x86_64-pc-windows-msvc -resource-dir=%S/Inputs/resource_dir -vctoolsdir "/fake" -### -- %s 2>&1 | FileCheck %s --check-prefix=SEARCH
// SEARCH: "-libpath:{{[^"]*}}resource_dir{{/|\\\\}}lib{{/|\\\\}}windows"
// SEARCH-SAME: "-libpath:/fake
