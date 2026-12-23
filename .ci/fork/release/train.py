#!/usr/bin/env python3
"""PGO training for build-windows.ps1 and build-selfhost-libs.ps1: compile a mix of real code with the instrumented compiler.

The mix is meant to look like what this compiler is used for: C++26 with libc++ and with Microsoft's library, mostly
without optimization, a lot of constant evaluation, and some large files of Clang itself. The files of the compile-time
benchmark (../compile-time) are not part of it, so that the benchmark stays honest.
"""

import argparse
import concurrent.futures
import json
import os
import pathlib
import re
import shutil
import subprocess
import sys

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parents[2]

# Compiled with /O2. More of these would give the optimizer too much weight: the frontend then gets slower.
CLANG_FILES = ["Sema/Sema.cpp"]

# directory in libcxx/test/std, number of tests to compile
LIBCXX_TESTS = {
    "ranges/range.adaptors": 18,
    "algorithms": 20,
    "containers/sequences": 12,
    "containers/associative": 6,
    "containers/unord": 6,
    "strings/basic.string": 10,
    "utilities/format": 8,
    "utilities/function.objects": 6,
    "utilities/variant": 4,
    "utilities/optional": 4,
    "utilities/tuple": 4,
    "utilities/memory": 6,
    "language.support": 4,
    "concepts": 4,
    "numerics": 4,
    "input.output": 3,
    "thread": 3,
    "re": 1,
}


def clang_jobs(build, out):
    commands = json.loads((build / "compile_commands.json").read_text())
    for name in CLANG_FILES:
        entry = next(c for c in commands if c["file"].replace("\\", "/").endswith("/clang/lib/" + name))
        # The build itself used clang-cl or clang++.
        msvc = " /Fo" in entry["command"]
        compiler = build / "bin" / ("clang-cl.exe" if msvc else "clang++.exe")
        command = re.sub(r'^("[^"]*"|\S+)', lambda _: f'"{compiler}"', entry["command"])
        command = re.sub(r'\s-fprofile-generate=("[^"]*"|\S*)|\s/Fd\S+', "", command)
        obj = str(out / f"{pathlib.Path(name).stem}.obj")
        output = (r"/Fo\S+", f'"/Fo{obj}"') if msvc else (r" -o \S+", f' -o "{obj}"')
        yield re.sub(output[0], lambda _: output[1], command), entry["directory"]


def libcxx_jobs(clang, libcxx, out):
    tests = ROOT / "libcxx" / "test"
    options = ["-std=c++26", "-nostdinc++", "-isystem", str(libcxx), f"-I{tests / 'support'}"]
    options += ["-D_DLL", "-D_MT", "-fexceptions", "-w"]
    count = 0
    for directory, number in LIBCXX_TESTS.items():
        files = sorted((tests / "std" / directory).glob("**/*.pass.cpp"))
        step = max(1, len(files) // number)
        for file in files[step // 2 :: step][:number]:
            mode = ["-O2"] if count % 8 == 0 else ["-O0", "-g", "-gcodeview"]
            yield [clang, "-c", str(file), "-o", str(out / f"libcxx{count}.obj"), *mode, *options], None
            count += 1
    evaluate = [clang, "-fsyntax-only", "-fconstexpr-steps=1000000000", str(HERE / "train-constexpr.cpp"), *options]
    yield evaluate, None


def msstl_jobs(clang, out):
    for standard in ("c++20", "c++23", "c++26"):
        obj = str(out / f"msstl-{standard}.obj")
        yield [clang, "-c", str(HERE / "train-msstl.cpp"), "-o", obj, "-O0", f"-std={standard}"], None


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--build", required=True, type=pathlib.Path, help="build folder of the instrumented compiler")
    parser.add_argument("--libcxx", required=True, type=pathlib.Path, help="include/c++/v1 of an install of the fork")
    parser.add_argument("--jobs", type=int, default=os.cpu_count())
    args = parser.parse_args()
    build = args.build.resolve()
    out = build / "training"
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir()
    clang = str(build / "bin" / "clang++.exe")
    environment = dict(os.environ, LLVM_PROFILE_FILE=str(out / "%8m.profraw"))

    def run(job):
        command, directory = job
        result = subprocess.run(
            command, cwd=directory, env=environment, capture_output=True, text=True, errors="replace"
        )
        return result, command

    jobs = [*clang_jobs(build, out), *libcxx_jobs(clang, args.libcxx.resolve(), out), *msstl_jobs(clang, out)]
    failed = 0
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as executor:
        for result, command in executor.map(run, jobs):
            if result.returncode:
                failed += 1
                print(f"failed: {command}\n{(result.stderr + result.stdout)[:1500]}\n")
    print(f"training: {len(jobs)} files, {failed} failed")
    # A few libc++ tests do not compile on Windows; more than that means the training is broken.
    return failed > len(jobs) / 10


if __name__ == "__main__":
    sys.exit(main())
