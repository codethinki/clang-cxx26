#!/usr/bin/env python3
"""Compare the compile time of this fork's compiler with a stock Clang.

    python .ci/fork/compile-time/run.py --clang <ours>/bin/clang++ --baseline <stock>/bin/clang++

Each file is compiled several times, in turn by both compilers, and the smallest CPU time counts, so other work on
the machine does little harm. The exit code is 1 if a file takes longer than the limit allows.

Use an installed release compiler (.ci/fork/release). A build without PGO is about 1.5 times slower and fails here, a
build with assertions is slower still.
"""

import argparse
import os
import pathlib
import subprocess
import sys

HERE = pathlib.Path(__file__).parent

# file, options, compared with the same file and these options on the same compiler (None: with the stock compiler)
FILES = [
    ("headers.cpp", ["-std=c++23", "-O0"], None),
    ("headers.cpp", ["-std=c++23", "-O2"], None),
    ("templates.cpp", ["-std=c++23", "-O0"], None),
    ("constexpr.cpp", ["-std=c++23", "-O0"], None),
    ("simd.cpp", ["-std=c++26", "-O0"], ["-DPLAIN"]),
]


def cpu_time(command):
    """User and kernel time of the command, in seconds (in reference cycles / 1e9 on Windows: finer than its times)."""
    if os.name != "nt":
        process = subprocess.Popen(command, stdout=subprocess.DEVNULL)
        _, status, usage = os.wait4(process.pid, 0)
        process.returncode = os.waitstatus_to_exitcode(status)
        time = usage.ru_utime + usage.ru_stime
    else:
        import ctypes

        process = subprocess.Popen(command, stdout=subprocess.DEVNULL)
        process.wait()
        cycles = ctypes.c_ulonglong()
        handle = ctypes.c_void_p(int(process._handle))
        ctypes.windll.kernel32.QueryProcessCycleTime(handle, ctypes.byref(cycles))
        time = cycles.value / 1e9
    if process.returncode:
        sys.exit(f"failed: {' '.join(command)}")
    return time


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--clang", required=True, help="clang++ of the fork")
    parser.add_argument("--baseline", required=True, help="clang++ of a stock release")
    parser.add_argument("--libcxx", help="include/c++/v1 of the fork, default: next to --clang")
    parser.add_argument("--runs", type=int, default=7)
    parser.add_argument("--limit", type=float, default=1.15, help="allowed ratio (default: %(default)s)")
    args = parser.parse_args()
    libcxx = args.libcxx or pathlib.Path(args.clang).resolve().parents[1] / "include" / "c++" / "v1"
    # -cc1 runs in the process of the driver, so its time is the time of the compiler.
    common = ["-fintegrated-cc1", "-fconstexpr-steps=1000000000", "-c", "-o", os.devnull]

    failed = False
    print(f"{'file':32}{'reference':>11}{'ours':>9}{'ratio':>8}")
    for name, options, reference in FILES:
        file = str(HERE / name)
        if reference is None:
            ours = [args.clang, *common, *options, file]
            other = [args.baseline, *common, *options, file]
        else:
            library = ["-nostdinc++", "-isystem", str(libcxx)]
            ours = [args.clang, *common, *options, *library, file]
            other = [*ours, *reference]
        times = [(cpu_time(other), cpu_time(ours)) for _ in range(args.runs)]
        a, b = (min(t) for t in zip(*times))
        slow = b > a * args.limit
        failed |= slow
        label = " ".join([name, options[-1], *(f"(vs. {o})" for o in reference or [])])
        print(f"{label:32}{a:11.3f}{b:9.3f}{b / a:7.2f}x{'  too slow' if slow else ''}")
    return failed


if __name__ == "__main__":
    sys.exit(main())
