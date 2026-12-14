#!/usr/bin/env bash
# measure-clangd.sh <clangd> <example> <count>
#
# The editor cost of one example macro: the wall time of
# `clangd --check=<file> --check-locations=false` (parse, build, diagnostics;
# not the per-token feature checks) on the large input of the example, and on
# a copy where every invocation is replaced by a string literal of the same
# length.
#
# Prints one line:  example count with_ms without_ms delta_ms with_errors without_errors
# delta_ms is what the macro invocations cost the editor. The error counts are
# clangd's "All checks completed, N errors" for each file; the "without" copy
# may report errors for later uses of the result that no longer compile.
#
# Run one clangd at a time; each file is timed three times, the median is kept.
set -euo pipefail

if [[ $# -ne 3 ]]; then
  echo "usage: $0 <clangd> <example> <count>" >&2
  exit 2
fi
clangd=$(realpath "$1")
example=$2
count=$3

here=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
repo=$(cd "$here/../../.." && pwd)
gen=$repo/clang/test/Reflection/macro-examples/Inputs/gen_large.py

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

flags=(-std=c++29 -nostdinc++
  -isystem "$repo/libcxx/include"
  -idirafter "$repo/build-libcxx/include/c++/v1"
  -I "$repo/cxx26/examples/macros/include")
if [[ $example == args ]]; then
  flags+=(-I "$repo/clang/test/Reflection/macro-examples/Inputs/lyra-stub")
fi
printf '%s\n' "${flags[@]}" > "$work/compile_flags.txt"

python3 -I "$gen" "$example" "$count" > "$work/with.cpp"

# The "without" copy. An invocation is `name!(...)` or `name!<...>(...)`, with
# the closing parenthesis found by balancing, skipping string and character
# literals. In declaration position it becomes `static_assert(true, "...")`
# (the `;` after the invocation stays), elsewhere the literal itself.
python3 -I - "$example" "$work/with.cpp" "$work/without.cpp" <<'PY'
import re, sys
example, src, dst = sys.argv[1:]
text = open(src).read()
decl = example in ("bitflags", "grammar", "args")
head = re.compile(r"\b" + re.escape(example) + r"!(<[^>]*>)?\(")

def close_of(text, i):
    """Index of the ')' matching the '(' just before position i."""
    depth = 1
    while i < len(text):
        c = text[i]
        if c in "\"'":
            i += 1
            while text[i] != c:
                i += 2 if text[i] == "\\" else 1
        elif c == "(":
            depth += 1
        elif c == ")":
            depth -= 1
            if depth == 0:
                return i
        i += 1
    raise SystemExit("unbalanced invocation of " + example)

out, pos, n = [], 0, 0
while True:
    m = head.search(text, pos)
    if not m:
        break
    end = close_of(text, m.end()) + 1
    length = end - m.start()
    if decl:
        prefix, suffix = 'static_assert(true, "', '")'
    else:
        prefix, suffix = '"', '"'
    fill = length - len(prefix) - len(suffix)
    if fill < 0:
        raise SystemExit("invocation too short to replace")
    out.append(text[pos:m.start()])
    out.append(prefix + "x" * fill + suffix)
    pos, n = end, n + 1
out.append(text[pos:])
if n == 0:
    raise SystemExit("no invocation of %s! found" % example)
open(dst, "w").write("".join(out))
PY

# Prints "<median wall ms> <error count>" for one file.
measure() {
  local file=$1 secs=() errors=0 i out
  for i in 1 2 3; do
    out=$({ /usr/bin/time -f 'TIME %e' "$clangd" --check="$file" --check-locations=false 2>&1 || true; })
    secs+=("$(sed -n 's/^TIME //p' <<<"$out" | tail -n1)")
    errors=$(sed -n 's/.*All checks completed, \([0-9]*\) errors.*/\1/p' <<<"$out" | tail -n1)
  done
  local median
  median=$(printf '%s\n' "${secs[@]}" | sort -n | sed -n 2p)
  awk -v s="$median" -v e="${errors:-?}" 'BEGIN { printf "%d %s\n", s * 1000 + 0.5, e }'
}

read -r with_ms with_err < <(measure "$work/with.cpp")
read -r without_ms without_err < <(measure "$work/without.cpp")
echo "$example $count $with_ms $without_ms $((with_ms - without_ms)) $with_err $without_err"
