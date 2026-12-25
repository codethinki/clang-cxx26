# Builds and installs a fast release compiler of this fork for Windows: PGO,
# ThinLTO and rpmalloc, like the official LLVM releases (those have no ThinLTO).
# Without these a compile takes about 1.5 times as long.
#
#   .ci/fork/release/build-windows.ps1 -Prefix <install> -Libcxx <older install>/include/c++/v1
#   .ci/fork/release/build-windows.ps1 -Prefix <install> -ProfileData <file>
#
# -Prefix:      the new install. It also gets the profile (share/clang.profdata).
# -Libcxx:      libc++ headers of any install of the fork, for the training.
# -ProfileData: reuse a profile and skip the training. A profile stays useful
#               for a long time: functions that changed are just not optimized
#               with it. Train again after an upstream merge. Use it in the
#               folder it was trained in: a part of the names depends on it.
# -Compiler:    bin folder of the clang-cl that builds. A profile only fits
#               the major version that wrote it.
param(
  [Parameter(Mandatory)] [string] $Prefix,
  [string] $Libcxx = "",
  [string] $ProfileData = "",
  [string] $Compiler = "$env:ProgramFiles\LLVM\bin",
  [string] $BuildDir = "build-release",
  [int] $Jobs = $env:NUMBER_OF_PROCESSORS
)
$ErrorActionPreference = "Stop"
if (-not $ProfileData -and -not $Libcxx) { throw "pass -Libcxx (to train a profile) or -ProfileData" }
[Diagnostics.Process]::GetCurrentProcess().PriorityClass = "BelowNormal"

$root = (Split-Path -Parent (Split-Path -Parent (Split-Path -Parent $PSScriptRoot))) -replace '\\', '/'
$Compiler = $Compiler -replace '\\', '/'
$build = "$root/$BuildDir"
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -property installationPath
Import-Module "$vs\Common7\Tools\Microsoft.VisualStudio.DevShell.dll"
Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments "-arch=x64 -host_arch=x64" | Out-Null

function Invoke-Checked([string] $What, [scriptblock] $Command) {
  $start = Get-Date
  & $Command
  if ($LASTEXITCODE -ne 0) { throw "$What failed" }
  Write-Host "$What`: $([int]((Get-Date) - $start).TotalSeconds) s"
}

# A function only gets its profile if both builds give it the same name. The name
# of a static function contains the source file, without this option with its
# path. The name of an anonymous namespace is a hash of the path as CMake spells
# it, and that changes (E:/ or E:\) when CMake runs again in the same folder: so
# always configure with --fresh.
$flags = "-Wno-backend-plugin -mllvm -static-func-full-module-prefix=false"
$common = @(
  "--fresh", "-DCMAKE_C_FLAGS=$flags", "-DCMAKE_CXX_FLAGS=/EHsc $flags"
  "-DCMAKE_BUILD_TYPE=Release", "-DLLVM_TARGETS_TO_BUILD=X86", "-DLLVM_ENABLE_LLD=ON"
  "-DCMAKE_C_COMPILER=$Compiler/clang-cl.exe", "-DCMAKE_CXX_COMPILER=$Compiler/clang-cl.exe"
  "-DLLVM_INCLUDE_TESTS=OFF", "-DLLVM_INCLUDE_BENCHMARKS=OFF", "-DLLVM_INCLUDE_EXAMPLES=OFF", "-DLLVM_INCLUDE_DOCS=OFF"
  "-DLLVM_ENABLE_ZLIB=OFF", "-DLLVM_ENABLE_ZSTD=OFF", "-DLLVM_ENABLE_LIBXML2=OFF", "-DLLVM_ENABLE_PLUGINS=OFF"
  "-DCLANG_ENABLE_STATIC_ANALYZER=OFF", "-DCLANG_ENABLE_OBJC_REWRITER=OFF"
)

if (-not $ProfileData) {
  Invoke-Checked "configure (instrumented)" {
    cmake -G Ninja -S "$root/llvm" -B "$build-instrumented" @common -DLLVM_ENABLE_PROJECTS=clang `
      -DLLVM_BUILD_INSTRUMENTED=IR -DLLVM_VP_COUNTERS_PER_SITE=6 -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
  }
  Invoke-Checked "build (instrumented)" { ninja -C "$build-instrumented" "-j$Jobs" clang }
  Invoke-Checked "training" {
    python "$PSScriptRoot/train.py" --build "$build-instrumented" --libcxx $Libcxx --jobs $Jobs
  }
  # A new name for each training: ninja then compiles everything again with it.
  $ProfileData = "$build-instrumented/clang-$(Get-Date -Format yyyyMMdd-HHmm).profdata"
  $raw = (Get-ChildItem "$build-instrumented/training/*.profraw").FullName
  Invoke-Checked "merge profiles" { & "$Compiler/llvm-profdata.exe" merge "-output=$ProfileData" $raw }
}
$ProfileData = (Resolve-Path $ProfileData).Path -replace '\\', '/'

# The runtimes are a CMake project of their own, built with the new compiler:
# PGO, ThinLTO and rpmalloc (which needs /MT) do not reach them.
Invoke-Checked "configure" {
  cmake -G Ninja -S "$root/llvm" -B $build @common "-DCMAKE_INSTALL_PREFIX=$Prefix" `
    "-DLLVM_ENABLE_PROJECTS=clang;clang-tools-extra;lld" "-DLLVM_ENABLE_RUNTIMES=libcxx;compiler-rt" `
    -DLLVM_INSTALL_TOOLCHAIN_ONLY=ON `
    -DLLVM_ENABLE_RPMALLOC=ON "-DLLVM_PROFDATA_FILE=$ProfileData" -DLLVM_ENABLE_LTO=Thin `
    -DLLVM_PARALLEL_LINK_JOBS=2 "-DCMAKE_EXE_LINKER_FLAGS=/machine:x64 /opt:lldltojobs=$([Math]::Max(1, [int]($Jobs / 2)))" `
    -DLIBCXX_INCLUDE_TESTS=OFF -DLIBCXX_INCLUDE_BENCHMARKS=OFF -DLIBCXX_INSTALL_MODULES=ON -DLIBCXX_USE_COMPILER_RT=ON `
    -DCOMPILER_RT_BUILD_SANITIZERS=OFF -DCOMPILER_RT_BUILD_XRAY=OFF -DCOMPILER_RT_BUILD_LIBFUZZER=OFF `
    -DCOMPILER_RT_BUILD_PROFILE=ON -DCOMPILER_RT_BUILD_CTX_PROFILE=OFF -DCOMPILER_RT_BUILD_MEMPROF=OFF -DCOMPILER_RT_BUILD_ORC=OFF
}
Invoke-Checked "build" { ninja -C $build "-j$Jobs" clang lld clangd clang-tidy clang-scan-deps llvm-ar runtimes }

foreach ($component in "clang", "clang-resource-headers", "clang-scan-deps", "clang-tidy", "clangd", "compiler-rt-headers", "lld", "llvm-ar", "llvm-lib") {
  Invoke-Checked "install $component" { cmake --install $build --component $component --prefix $Prefix | Out-Null }
}
Invoke-Checked "install the builtins" { cmake --install "$build/runtimes/builtins-bins" --prefix $Prefix | Out-Null }
Invoke-Checked "install the runtimes" { cmake --install "$build/runtimes/runtimes-bins" --prefix $Prefix | Out-Null }
Copy-Item $ProfileData "$Prefix/share/clang.profdata"

# The program and c++.dll must share one C runtime.
Invoke-Checked "check the install" {
  $env:PATH = "$Prefix/bin;$env:PATH"
  $check = "$build/check-install.exe"
  & "$Prefix/bin/clang++.exe" -std=c++26 -nostdinc++ -isystem "$Prefix/include/c++/v1" -D_DLL -D_MT -fexceptions `
    "$PSScriptRoot/check-install.cpp" -o $check -fuse-ld=lld -nostdlib -nostartfiles "-L$Prefix/lib" `
    -lc++ -lmsvcrt -lmsvcprt -lvcruntime -lucrt -lkernel32 "-Wl,/subsystem:console"
  if ($LASTEXITCODE -eq 0) { & $check }
}

# Programs find the builtins of compiler-rt without an option: with both linkers,
# with LTO, and in a debug build that is linked the way CMake does it.
foreach ($test in "int128_division_and_conversion.sh.cpp", "float16_conversion.pass.cpp") {
  $source = "$root/libcxx/test/extensions/clang/$test"
  $check = "$build/check-builtins"
  foreach ($options in "-O0 -fuse-ld=link", "-O2 -fuse-ld=link", "-O2 -fuse-ld=lld", "-O2 -flto=thin -fuse-ld=lld") {
    Invoke-Checked "$test $options" {
      & "$Prefix/bin/clang++.exe" -std=c++26 $options.Split(" ") $source -o "$check.exe"
      if ($LASTEXITCODE -eq 0) { & "$check.exe" }
    }
  }
  Invoke-Checked "$test in a debug build" {
    & "$Prefix/bin/clang++.exe" -std=c++26 -g -gcodeview -D_DEBUG -D_DLL -D_MT -Xclang --dependent-lib=msvcrtd -c $source -o "$check.obj"
    if ($LASTEXITCODE -eq 0) {
      & "$Prefix/bin/clang++.exe" -fuse-ld=lld-link -nostartfiles -nostdlib "$check.obj" -o "$check.exe" -lkernel32 -loldnames
    }
    if ($LASTEXITCODE -eq 0) { & "$check.exe" }
  }
}
