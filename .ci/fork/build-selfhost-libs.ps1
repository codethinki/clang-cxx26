# Builds the Clang libraries (clang-libraries, X86 only) with this fork's own
# compiler and libc++, for tools built with the same toolchain (c+2's cp2).
# See .ci/fork/SELFHOST.md.
#
#   .ci/fork/build-selfhost-libs.ps1 -Install <fork install> -Toolchain <clang-cxx26.cmake>
#
# -Install:   a fork install (bin/clang++.exe, include/c++/v1, lib/c++.lib).
# -Toolchain: a CMake toolchain file that uses it (c+2's
#             cmake/toolchains/clang-cxx26.cmake; reads CP2_CLANG_ROOT).
# -Train:     build with PGO: first build an instrumented clang and train it
#             (.ci/fork/release/train.py). The profile stays in
#             <BuildDir>-instrumented/clang.profdata.
# -ProfileData: reuse such a profile. It only fits this folder and compiler.
param(
  [Parameter(Mandatory)] [string] $Install,
  [Parameter(Mandatory)] [string] $Toolchain,
  [string] $BuildDir = "build-selfhost-libs",
  [string] $Prefix = "",
  [switch] $Train,
  [string] $ProfileData = "",
  [switch] $Fresh
)
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
if (-not $Prefix) { $Prefix = "$root\$BuildDir\install" }

$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -property installationPath
Import-Module "$vs\Common7\Tools\Microsoft.VisualStudio.DevShell.dll"
Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments "-arch=x64 -host_arch=x64" | Out-Null
$env:PATH = "$Install\bin;$env:PATH"
Set-Location $root
if ($Fresh) { Remove-Item -Recurse -Force $BuildDir -ErrorAction SilentlyContinue }

# libc++ built for the vcruntime ABI leaves std::set_new_handler and a few
# other functions to msvcprt (upstream libc++'s clang-cl test configs link
# it too). CMake's platform defaults replace a toolchain's
# CMAKE_CXX_STANDARD_LIBRARIES_INIT, so append it here.
$stdlibs = "-lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32 -loldnames -lmsvcprt"

$options = @(
  "-DCMAKE_TOOLCHAIN_FILE=$Toolchain", "-DCP2_CLANG_ROOT=$Install"
  "-DCMAKE_BUILD_TYPE=Release", "-DCMAKE_INSTALL_PREFIX=$Prefix"
  "-DCMAKE_CXX_STANDARD_LIBRARIES=$stdlibs"
  "-DLLVM_ENABLE_PROJECTS=clang", "-DLLVM_TARGETS_TO_BUILD=X86"
  "-DLLVM_INCLUDE_TESTS=OFF", "-DLLVM_INCLUDE_BENCHMARKS=OFF", "-DLLVM_INCLUDE_EXAMPLES=OFF", "-DLLVM_INCLUDE_DOCS=OFF"
  "-DCLANG_INCLUDE_TESTS=OFF", "-DCLANG_INCLUDE_DOCS=OFF", "-DCLANG_ENABLE_ARCMT=OFF"
  "-DLLVM_ENABLE_ZLIB=OFF", "-DLLVM_ENABLE_ZSTD=OFF", "-DLLVM_ENABLE_LIBXML2=OFF", "-DLLVM_ENABLE_BINDINGS=OFF"
)

# A profile fits only a build with the same compiler, options and file paths,
# so these libraries cannot use the one of the installed compiler, which stock
# clang-cl built. --fresh: see .ci/fork/release/build-windows.ps1.
if ($Train) {
  $instrumented = "$BuildDir-instrumented"
  cmake --fresh -G Ninja -S llvm -B $instrumented @options -DLLVM_BUILD_INSTRUMENTED=IR -DLLVM_VP_COUNTERS_PER_SITE=6 `
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
  if ($LASTEXITCODE -ne 0) { throw "configure (instrumented) failed" }
  ninja -C $instrumented -j $env:NUMBER_OF_PROCESSORS clang llvm-profdata
  if ($LASTEXITCODE -ne 0) { throw "build (instrumented) failed" }
  python .ci/fork/release/train.py --build $instrumented --libcxx "$Install/include/c++/v1"
  if ($LASTEXITCODE -ne 0) { throw "training failed" }
  $ProfileData = "$root\$instrumented\clang.profdata"
  & "$instrumented\bin\llvm-profdata.exe" merge "-output=$ProfileData" (Get-ChildItem "$instrumented\training\*.profraw").FullName
  if ($LASTEXITCODE -ne 0) { throw "merging the profiles failed" }
}
if ($ProfileData) { $options += "--fresh", "-DLLVM_PROFDATA_FILE=$((Resolve-Path $ProfileData).Path -replace '\\', '/')" }

cmake -G Ninja -S llvm -B $BuildDir @options
if ($LASTEXITCODE -ne 0) { throw "configure failed" }
ninja -C $BuildDir -k 0 -j $env:NUMBER_OF_PROCESSORS clang-libraries
if ($LASTEXITCODE -ne 0) { throw "build failed" }
