#!/usr/bin/env bash
# measure-clangd.sh <clangd> <example> <count>
#
# The editor cost of one example macro: the wall time of
# `clangd --check=<file> --check-locations=false` (parse, build, diagnostics;
# not the per-token feature checks) on the large input of the example, and on
# a copy where every invocation is replaced by a string literal of the same
# length, and a copy "stripped" of the uses: the generated file cut after the
# line holding its last invocation, so only the invocations remain.
#
# Prints one line:
#   example count with_ms without_ms delta_ms uses_stripped_ms with_errors without_errors stripped_errors
# delta_ms = with_ms - without_ms. It is not purely macro cost: the "without"
# copy also loses the later uses of the result (they no longer compile and are
# cheap), which the "with" file analyses. uses_stripped_ms is the time with the
# invocations but none of the generator's uses, so it isolates the invocations.
# The error counts are clangd's "All checks completed, N errors".
#
# Run one clangd at a time; each file is timed three times (each run under a
# 600 s timeout, and the three error counts must agree), the median is kept.
# Any failed run stops the script with a message on stderr.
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

out, pos, n, last = [], 0, 0, 0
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
    pos, n, last = end, n + 1, end
out.append(text[pos:])
if n == 0:
    raise SystemExit("no invocation of %s! found" % example)
open(dst, "w").write("".join(out))
# The uses stripped: everything after the line holding the last invocation.
eol = text.find("\n", last)
open(dst.replace("without.cpp", "nouses.cpp"), "w").write(text[: len(text) if eol < 0 else eol + 1])
PY

# measure <file>: prints "<median wall ms> <error count>". Fails loudly (stderr
# message naming the example, file and run, exit 1) when a run times out,
# crashes, prints no time, or its error count differs from the other runs.
measure() {
  local file=$1 i out rc t e secs=() errs=()
  for i in 1 2 3; do
    rc=0
    out=$(timeout 600 /usr/bin/time -f 'TIME %e' "$clangd" --check="$file" --check-locations=false 2>&1) || rc=$?
    t=$(sed -n 's/^TIME \([0-9.]*\)$/\1/p' <<<"$out" | tail -n1)
    e=$(sed -n 's/.*All checks completed, \([0-9]*\) errors.*/\1/p' <<<"$out" | tail -n1)
    # clangd --check exits non-zero when it counted errors; 124 is a timeout and
    # anything above is a signal, so those fail.
    if [[ -z $t || -z $e ]] || (( rc >= 124 || (rc != 0 && e == 0) )); then
      echo "measure-clangd: $example: $(basename "$file") run $i failed (exit $rc, time '${t}', errors '${e}')" >&2
      exit 1
    fi
    secs+=("$t")
    errs+=("$e")
  done
  if [[ ${errs[0]} != "${errs[1]}" || ${errs[0]} != "${errs[2]}" ]]; then
    echo "measure-clangd: $example: $(basename "$file") error counts differ between runs: ${errs[*]}" >&2
    exit 1
  fi
  local median
  median=$(printf '%s\n' "${secs[@]}" | sort -n | sed -n 2p)
  awk -v s="$median" -v e="${errs[0]}" 'BEGIN { printf "%d %s\n", s * 1000 + 0.5, e }'
}

result=$(measure "$work/with.cpp")
read -r with_ms with_err <<<"$result"
result=$(measure "$work/without.cpp")
read -r without_ms without_err <<<"$result"
result=$(measure "$work/nouses.cpp")
read -r nouses_ms nouses_err <<<"$result"
echo "$example $count $with_ms $without_ms $((with_ms - without_ms)) $nouses_ms $with_err $without_err $nouses_err"
