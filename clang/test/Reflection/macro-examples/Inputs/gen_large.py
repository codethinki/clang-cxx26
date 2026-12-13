#!/usr/bin/env python3
"""Prints a complete large .cpp for one expression-macro example.

    gen_large.py <example> <count>

Each example task adds its own subcommand.
"""
import argparse
import sys


def bitflags(count):
    """One bitflags! of `count` (at most 64) single-bit flags on std::uint64_t,
    and a last flag 'all' that ORs every one of them."""
    if count > 64:
        sys.exit("bitflags holds at most 64 single-bit flags")
    names = ["flag%d" % i for i in range(count)]
    flags = ["%s = 1ull << %d" % (n, i) for i, n in enumerate(names)]
    flags.append("all = " + (" | ".join(names) if names else "0"))
    out = ["#include <bitflags.h>", "#include <cstdint>", "",
           "bitflags!(large_set : std::uint64_t {"]
    out += ["    %s," % f for f in flags]
    out += ["});", ""]
    if count:
        out.append("static_assert(large_set::%s.bits() == 1ull << %d);" % (names[-1], count - 1))
    out.append("static_assert(large_set::all.bits() == %s);" %
               ("~0ull" if count == 64 else "(1ull << %d) - 1" % count if count else "0ull"))
    out.append("static_assert(sizeof(large_set) == 8);")
    return "\n".join(out) + "\n"


def qty(count):
    """One qty! of `count` terms, all lengths, in a mix of units, and a check
    of its value against the same left-to-right sum in metres computed here."""
    units = [("km", 1000.0), ("m", 1.0), ("cm", 0.01), ("mm", 0.001)]
    terms = []
    total = 0.0
    for i in range(count):
        name, scale = units[i % len(units)]
        terms.append("%d %s" % (i + 1, name))
        total += (i + 1) * scale
    return "\n".join([
        "#include <qty.h>",
        "#include <type_traits>",
        "",
        "constexpr auto big = qty!(" + " + ".join(terms) + ");",
        "static_assert(std::is_same_v<decltype(big), const units::quantity<units::dim<1, 0, 0>>>);",
        "static_assert(big.value == %r);" % total,
    ]) + "\n"


def json(count):
    """One json! with `count` scalar keys in three levels of nested objects
    (a third of them at each level, mixing integers, doubles, strings, bools,
    hyphenated keys and small arrays), and checks of a value at each level."""
    per_level = max(count // 3, 1)

    def level(depth):
        members = []
        for i in range(per_level):
            if i % 5 == 0:
                members.append('"k%d-%d": %d' % (depth, i, i))
            elif i % 5 == 1:
                members.append('"k%d_%d": "text%d"' % (depth, i, i))
            elif i % 5 == 2:
                members.append('"k%d_%d": %s' % (depth, i, '[%d, %d]' % (i, i + 1) if i % 10 == 2 else '"text%d"' % i))
            elif i % 5 == 3:
                members.append('"k%d_%d": %s' % (depth, i, "true" if i % 2 else "false"))
            else:
                members.append('"k%d_%d": %d.5' % (depth, i, i))
        return members

    inner = "{" + ", ".join(level(3)) + "}"
    middle = "{" + ", ".join(level(2) + ['"level3": ' + inner]) + "}"
    outer = "{" + ", ".join(level(1) + ['"level2": ' + middle]) + "}"
    return "\n".join([
        "#include <json.h>",
        "#include <cstdint>",
        "#include <string_view>",
        "#include <type_traits>",
        "",
        "constexpr auto big = json!(" + outer + ");",
        "static_assert(big.k1_0 == 0);",
        "static_assert(big.level2.k2_0 == 0);",
        "static_assert(big.level2.level3.k3_0 == 0);",
        "static_assert(std::is_same_v<decltype(big.k1_1), std::string_view>);",
        'static_assert(big.level2.level3.k3_1 == "text1");',
    ]) + "\n"


def main(argv):
    parser = argparse.ArgumentParser(
        description="Print a generated stress .cpp for an expression-macro example.")
    sub = parser.add_subparsers(dest="example", metavar="<example>")
    sub.required = True
    p = sub.add_parser("bitflags", help="a bitflags! with <count> single-bit flags")
    p.add_argument("count", type=int)
    p = sub.add_parser("qty", help="a qty! of <count> terms of one dimension")
    p.add_argument("count", type=int)
    p = sub.add_parser("json", help="a json! with <count> keys in three levels of objects")
    p.add_argument("count", type=int)
    args = parser.parse_args(argv)
    if args.example == "bitflags":
        sys.stdout.write(bitflags(args.count))
    elif args.example == "qty":
        sys.stdout.write(qty(args.count))
    elif args.example == "json":
        sys.stdout.write(json(args.count))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
