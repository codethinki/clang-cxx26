#!/usr/bin/env python3
"""Selects the tests this fork's CI runs for a change.

Usage: select_tests.py [Linux|Windows]

Uses upstream's file-to-project mapping (.ci/compute_projects.py), then
narrows it to what fits a hosted runner (4 cores, 6 hours):

- Project check targets run in full, but only for the projects this fork
  builds (clang, clang-tools-extra, lld, llvm).
- Runtime test suites (libc++ and friends) are far too slow to run in full.
  Only the test directories the change touches run, through LIT_FILTER.

Prints GitHub step outputs (key=value lines).
"""

import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
import compute_projects  # noqa: E402

ALLOWED_CHECK_TARGETS = {"check-llvm", "check-clang", "check-clang-tools", "check-lld"}
RUNTIME_CHECK_TARGETS = {
    "libcxx": "check-cxx",
    "libcxxabi": "check-cxxabi",
    "libunwind": "check-unwind",
}
# The Windows build uses the C++ runtime of Visual Studio, so libc++ is the only
# of these runtimes built there (.ci/fork/windows.cmake).
PLATFORM_RUNTIMES = {
    "Linux": {"libcxx", "libcxxabi", "libunwind"},
    "Windows": {"libcxx"},
}


def changed_files() -> list[str]:
    out = subprocess.run(
        ["git", "diff", "--name-only", "HEAD~1...HEAD"],
        check=True,
        capture_output=True,
        text=True,
    ).stdout
    return [line.strip() for line in out.splitlines() if line.strip()]


def split(value: str) -> set[str]:
    return {item for item in re.split(r"[;\s]+", value) if item}


def main() -> None:
    platform = sys.argv[1] if len(sys.argv) > 1 else "Linux"
    # No carriage returns in the step outputs on Windows.
    sys.stdout.reconfigure(newline="\n")

    override = os.environ.get("CHECK_TARGETS_OVERRIDE", "").strip()
    if override:
        print(f"check_targets={override}")
        print("runtime_check_targets=")
        print("runtime_lit_filter=")
        return

    files = changed_files()
    env = compute_projects.get_env_variables(files, platform)
    check_targets = sorted(split(env["project_check_targets"]) & ALLOWED_CHECK_TARGETS)

    runtime_targets = set()
    test_dirs = set()
    sources_without_tests = set()
    for path in files:
        project, _, rest = path.partition("/")
        if project not in PLATFORM_RUNTIMES[platform]:
            continue
        if rest.startswith("test/"):
            runtime_targets.add(RUNTIME_CHECK_TARGETS[project])
            test_dirs.add(os.path.dirname(rest[len("test/"):]))
        else:
            sources_without_tests.add(project)

    for project in sorted(sources_without_tests):
        if RUNTIME_CHECK_TARGETS[project] not in runtime_targets:
            print(
                f"::warning::{project} sources changed without test changes; "
                f"run {RUNTIME_CHECK_TARGETS[project]} locally",
                file=sys.stderr,
            )

    lit_filter = "|".join(re.escape(d) for d in sorted(test_dirs) if d)
    print(f"check_targets={' '.join(check_targets)}")
    print(f"runtime_check_targets={' '.join(sorted(runtime_targets)) if lit_filter else ''}")
    print(f"runtime_lit_filter={lit_filter}")


if __name__ == "__main__":
    main()
