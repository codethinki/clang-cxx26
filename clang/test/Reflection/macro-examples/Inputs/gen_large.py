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


def html(count):
    """One html! of `count` elements (a list of items, each with a few
    attributes, nested to depth 5) with 50 holes, inside a constexpr function
    over constexpr values, and a check of the string it makes against the
    same markup rendered here."""
    holes = 50
    values = ["v%d" % i for i in range(holes)]
    depth = 5
    # The tree: sections nested depth - 1 deep, each level holding items
    # until `count` elements are used.
    markup = []
    expected = []
    used = 0
    hole = 0

    def element(level):
        nonlocal used, hole
        used += 1
        i = used
        attributes = ' class="c%d" data-n="%d"' % (i % 7, i)
        # Every tenth text has a character that needs escaping.
        amp = " &" if i % 10 == 0 else ""
        text_markup = '"item %d%s"' % (i, amp)
        text_expected = "item %d%s" % (i, amp.replace("&", "&amp;"))
        if hole < holes and i % (max(count // holes, 1)) == 0:
            text_markup += " { %s }" % values[hole]
            text_expected += "%d" % hole
            hole += 1
        tag = "div" if level < depth - 1 else "li"
        m = "<%s%s>" % (tag, attributes)
        e = "<%s%s>" % (tag, attributes)
        inner_m, inner_e = "", ""
        if level < depth - 1 and used < count:
            for _ in range(3):
                if used >= count:
                    break
                cm, ce = element(level + 1)
                inner_m += cm
                inner_e += ce
        return (m + text_markup + inner_m + "</%s>" % tag,
                e + text_expected + inner_e + "</%s>" % tag)

    while used < count:
        m, e = element(0)
        markup.append(m)
        expected.append(e)
    assert hole == holes, hole
    body = "".join(markup)
    out = ["#include <html.h>", "#include <string>", "",
           "constexpr std::string page() {"]
    out += ["  int %s = %d;" % (v, i) for i, v in enumerate(values)]
    out += ["  return html!(" + body + ");", "}", ""]
    text = "".join(expected)
    out.append("static_assert(page() == \"%s\");" % text.replace("\\", "\\\\").replace('"', '\\"'))
    return "\n".join(out) + "\n"


def format(count):
    """One format! with `count` captures in one string (every tenth with a
    width spec, every seventh one used twice), inside a constexpr function
    over local variables, and a check of the string it makes against the
    same text rendered here. Each value is one digit: libc++'s constexpr
    std::format fails when its output is longer than 256 characters."""
    fmt = []
    expected = []
    for i in range(count):
        digit = i % 10
        if i % 10 == 0:
            fmt.append("{v%d:>2}" % i)
            expected.append("%2d" % digit)
        else:
            fmt.append("{v%d}" % i)
            expected.append("%d" % digit)
        if i % 7 == 0:
            fmt.append("{v%d}" % i)
            expected.append("%d" % digit)
    assert len("".join(expected)) < 256
    out = ["#include <format.h>", "#include <string>", "", "constexpr std::string big() {"]
    out += ["  int v%d = %d;" % (i, i % 10) for i in range(count)]
    out += ['  return format!("%s");' % "".join(fmt), "}", ""]
    out.append('static_assert(big() == "%s");' % "".join(expected))
    return "\n".join(out) + "\n"


def tex(count):
    """One tex! of `count` terms over 50 single-letter variables (every letter
    but x and n, which are an array and its index), in eight shapes (products,
    fractions, powers, roots, subscripts, a constant fraction), inside a
    constexpr function, and a check of its value against the same terms summed
    left to right here (every operation is one IEEE operation in the order the
    macro emits it, so the values are bit for bit equal)."""
    import math
    letters = [c for c in "abcdefghijklmnopqrstuvwyzABCDEFGHIJKLMNOPQRSTUVWXYZ" if c != "n"]
    assert len(letters) == 50, len(letters)
    values = {c: 1.0 + 0.25 * i for i, c in enumerate(letters)}
    x = [1.5, 2.5, 3.5, 4.5]
    n = 1
    used = set()

    def var(j):
        c = letters[j % 50]
        used.add(c)
        return c

    terms = []
    total = None
    for k in range(count):
        v1, v2, v3 = var(3 * k), var(3 * k + 1), var(3 * k + 2)
        shape = k % 8
        if shape == 0:
            coefficient = (k % 7 + 1) * 0.5
            text = "%r %s" % (coefficient, v1)
            value = coefficient * values[v1]
        elif shape == 1:
            text = "\\frac{%s}{%s} %s" % (v1, v2, v3)
            value = values[v1] / values[v2] * values[v3]
        elif shape == 2:
            text = "%s^2" % v1
            value = values[v1] * values[v1]
        elif shape == 3:
            text = "\\sqrt{%s} \\cdot 2" % v1
            value = math.sqrt(values[v1]) * 2.0
        elif shape == 4:
            text = "x_n %s" % v1
            value = x[n] * values[v1]
        elif shape == 5:
            text = "\\frac{%d}{7} %s" % (k, v1)
            value = k / 7.0 * values[v1]
        elif shape == 6:
            text = "(%s + %s)^2" % (v1, v2)
            s = values[v1] + values[v2]
            value = s * s
        else:
            text = "%s^{-1}" % v1
            value = 1.0 / values[v1]
        if total is None:
            terms.append(text)
            total = value
        elif (k // 8) % 2 == 0:
            terms.append("+ " + text)
            total = total + value
        else:
            terms.append("- " + text)
            total = total - value
    assert len(used) == 50 or count < 17, len(used)
    out = ["#include <tex.h>", "", "constexpr double big() {"]
    out += ["  double %s = %r;" % (c, values[c]) for c in letters]
    out += ["  double x[4] = {%s};" % ", ".join(repr(v) for v in x), "  int n = %d;" % n]
    out += ["  return tex!(" + " ".join(terms) + ");", "}", ""]
    out.append("static_assert(big() == %r);" % total)
    return "\n".join(out) + "\n"


def sql(count):
    """One sql! with a WHERE clause of `count` comparisons (groups of ten
    joined by AND, the groups by OR; every fifth comparison is negated, every
    fourth a `{parameter}`, and the literals are integers, doubles and
    strings), over three constant rows, and a check of the rows it selects
    against the same predicate evaluated here."""
    import operator
    ops = [("=", operator.eq), ("<>", operator.ne), ("<", operator.lt),
           ("<=", operator.le), (">", operator.gt), (">=", operator.ge)]
    rows = [(1, 0.5, "x", 3), (50, 10.5, "y", 7), (100, 99.5, "z", 11)]
    names = ["a", "b", "s", "c"]
    limit = 7  # the value of the parameter `lim`
    comparisons = []
    for k in range(count):
        # Group g is made true for row g % 2 (every comparison in it is chosen
        # to hold there), so the OR over the groups selects rows 0 and 1.
        target = rows[(k // 10) % 2]
        column = k % 4
        negated = k % 5 == 4
        if column == 0:
            candidates = [(v, "%d" % v) for v in (0, 1, 2, 49, 50, 51, 99, 100, 101)]
        elif column == 1:
            candidates = [(v, "%r" % v) for v in (0.25, 0.5, 10.0, 10.5, 99.0, 99.5)]
        elif column == 2:
            candidates = [(v, '"%s"' % v) for v in ("x", "y", "z")]
        else:
            candidates = [(limit, "{lim}")]
        choices = [(symbol, op, text, value)
                   for symbol, op in ops for value, text in candidates
                   if op(target[column], value) != negated]
        symbol, op, text, value = choices[(k * 7) % len(choices)]
        comparisons.append((names[column], symbol, op, text, value, negated))

    def holds(row, c):
        name, symbol, op, text, value, negated = c
        result = op(row[names.index(name)], value)
        return not result if negated else result

    groups = [comparisons[i:i + 10] for i in range(0, count, 10)]
    selected = [r for r in rows if any(all(holds(r, c) for c in g) for g in groups)]
    assert 0 < len(selected) < len(rows) or count < 20, selected

    def text_of(c):
        name, symbol, op, text, value, negated = c
        return ("NOT " if negated else "") + "%s %s %s" % (name, symbol, text)

    where = " OR ".join(" AND ".join(text_of(c) for c in g) for g in groups)
    out = ["#include <sql.h>", "#include <array>", "#include <string_view>", "",
           "namespace large {", "struct table {", "  int a;", "  double b;",
           "  std::string_view s;", "  int c;", "};", "} // namespace large", "",
           "constexpr int lim = %d;" % limit, "",
           "constexpr auto big = sql!<^^large>(SELECT a, s FROM table WHERE %s);" % where, "",
           "constexpr std::array<large::table, 3> rows{{"]
    out += ['    {%d, %r, "%s", %d},' % (r[0], r[1], r[2], r[3]) for r in rows]
    out += ["}};", "",
            "static_assert(big.run(rows).size() == %d);" % len(selected)]
    for i, r in enumerate(selected):
        out.append('static_assert(std::get<0>(big.run(rows)[%d]) == %d);' % (i, r[0]))
    return "\n".join(out) + "\n"


def regex(count):
    """One regex! of `count` named groups (at most 26 * 26), each `(?<xy>\\d)` joined
    by '-', closed by '$': 200 characters for 20 groups. The input is one
    digit per group; the checks read the first and the last group of the
    match and the whole match against the same text built here."""
    if count > 26 * 26:
        sys.exit("regex holds at most 676 groups")
    names = ["%s%s" % (chr(97 + i // 26), chr(97 + i % 26)) for i in range(count)]
    pattern = "-".join("(?<%s>\\d)" % n for n in names) + "$"
    text = "-".join(str(i % 10) for i in range(count))
    out = ["#include <regex.h>", "#include <string_view>", "",
           "constexpr std::string_view input = \"%s\";" % text,
           "constexpr auto big = regex!(R\"(%s)\");" % pattern, "",
           "static_assert(big.match(input).has_value());",
           "static_assert(big.match(input)->whole == input);",
           "static_assert(big.search(input)->whole == input);"]
    if count:
        out.append("static_assert(big.match(input)->%s == \"0\");" % names[0])
        out.append("static_assert(big.match(input)->%s == \"%d\");" % (names[-1], (count - 1) % 10))
    out.append("static_assert(!big.match(\"x\").has_value());")
    return "\n".join(out) + "\n"


def grammar(count):
    """One grammar! of `count` rules (at least 10): a chain, each rule a
    literal, a choice of the next rule, a class repeated or (every tenth) a
    parenthesized reference back ten rules, and a repetition of `, next`;
    the last rule is a literal. The back references make a cycle of ten rules
    every tenth rule, so those references are std::unique_ptr; and a check of
    the type of the last rule."""
    if count < 10:
        sys.exit("grammar needs at least 10 rules")
    rules = []
    for i in range(count - 1):
        alternatives = "r%d / ['a'-'z']+" % (i + 1)
        if i % 10 == 9:
            alternatives += ' / "(" r%d ")"' % (i - 9)
        rules.append('  r%d = "t%d" (%s) ("," r%d)*;' % (i, i, alternatives, i + 1))
    rules.append('  r%d = "end";' % (count - 1))
    return "\n".join([
        "#include <grammar.h>",
        "#include <memory>",
        "#include <string_view>",
        "#include <tuple>",
        "#include <type_traits>",
        "#include <variant>",
        "#include <vector>",
        "",
        "grammar!(large {",
    ] + rules + [
        "});",
        "",
        "static_assert(std::is_same_v<decltype(large::r%d::value), std::string_view>);" % (count - 1),
        "static_assert(std::is_same_v<decltype(large::parse_r0(\"\"))::value_type, large::r0>);",
        "static_assert(std::is_same_v<std::tuple_element_t<1, decltype(large::r9::value)>,",
        "                             std::variant<large::r10, std::vector<std::string_view>,",
        "                                          std::tuple<std::string_view, std::unique_ptr<large::r0>,",
        "                                                     std::string_view>>>);",
    ]) + "\n"


def args_example(count):
    """One args! of `count` entries (at most 52, each short flag a distinct
    letter) and a positional argument: a switch with a short flag, an int with
    a default, a dashed flag holding a std::string with a default, a vector
    and (nested, ending in '>>=') a map of vectors, in turn; and checks of the
    member types."""
    if count > 52:
        sys.exit("args holds at most 52 entries")
    letters = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"
    entries = []
    checks = []
    for i in range(count):
        kind = i % 5
        if kind == 0:
            entries.append('  -%s --flag%d "Flag %d";' % (letters[i], i, i))
            checks.append(("flag%d" % i, "bool"))
        elif kind == 1:
            entries.append('  --opt%d <N: int> = %d "Option %d";' % (i, i, i))
            checks.append(("opt%d" % i, "int"))
        elif kind == 2:
            entries.append('  --dash-opt-%d <S: std::string> = "s%d" "Option %d";' % (i, i, i))
            checks.append(("dash_opt_%d" % i, "std::string"))
        elif kind == 3:
            entries.append('  --list%d <L: std::vector<int>> "Option %d";' % (i, i))
            checks.append(("list%d" % i, "std::vector<int>"))
        else:
            entries.append('  --map%d <M: std::map<std::string, std::vector<int>>>= {} "Option %d";' % (i, i))
            checks.append(("map%d" % i, "std::map<std::string, std::vector<int>>"))
    entries.append('  <input: std::string> "Input file";')
    out = ["#include <lyra/lyra.hpp>", "#include <args.h>", "#include <map>", "#include <string>",
           "#include <type_traits>", "#include <vector>", "", "args!(large {"]
    out += entries
    out += ["});", ""]
    for member, type in checks:
        out.append("static_assert(std::is_same_v<decltype(large::options::%s), %s>);" % (member, type))
    out.append("static_assert(std::is_same_v<decltype(large::options::input), std::string>);")
    out.append("large::options o = large::parse(0, nullptr);")
    return "\n".join(out) + "\n"


def tr(count):
    """One catalog of `count` keys in groups of ten (`group<g>.msg<i>`), every
    third text with a {name} placeholder and every seventh with two, and 20
    invocations spread over the catalog, in functions, each checked to be a
    std::string."""
    entries = []
    uses = {}
    for i in range(count):
        key = "group%d.msg%d" % (i // 10, i % 10)
        kind = i % 21
        if kind % 7 == 0 and kind != 0:
            text, names = "{x} of {y} (%d)" % i, ["x", "y"]
        elif i % 3 == 0:
            text, names = "message %d for {who}" % i, ["who"]
        else:
            text, names = "message %d" % i, []
        entries.append('    {"%s", "%s"},' % (key, text))
        uses[i] = (key, names)
    out = ["#include <tr.h>", "#include <string>", "#include <type_traits>", "",
           "inline constexpr i18n::catalog messages = {"]
    out += entries
    out += ["};", ""]
    invocations = min(20, count)
    for n in range(invocations):
        i = count - 1 if n == invocations - 1 else (n * 37) % count
        key, names = uses[i]
        args = "".join(", %s = %d" % (name, k) for k, name in enumerate(names))
        out.append("std::string use%d() { return tr!<messages>(%s%s); }" % (n, key, args))
    out.append("")
    out.append("static_assert(std::is_same_v<decltype(use0()), std::string>);")
    return "\n".join(out) + "\n"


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
    p = sub.add_parser("html", help="an html! of <count> elements, depth 5, 50 holes")
    p.add_argument("count", type=int)
    p = sub.add_parser("format", help="a format! with <count> captures in one string")
    p.add_argument("count", type=int)
    p = sub.add_parser("tex", help="a tex! of <count> terms over 50 variables")
    p.add_argument("count", type=int)
    p = sub.add_parser("sql", help="a sql! with a WHERE clause of <count> comparisons")
    p.add_argument("count", type=int)
    p = sub.add_parser("regex", help="a regex! of <count> named groups, 10 characters each")
    p.add_argument("count", type=int)
    p = sub.add_parser("grammar", help="a grammar! of <count> rules (at least 10) in a chain, with cycles")
    p.add_argument("count", type=int)
    p = sub.add_parser("args", help="an args! of <count> entries (at most 52) and a positional argument")
    p.add_argument("count", type=int)
    p = sub.add_parser("tr", help="a catalog of <count> keys and 20 tr! invocations")
    p.add_argument("count", type=int)
    args = parser.parse_args(argv)
    if args.example == "bitflags":
        sys.stdout.write(bitflags(args.count))
    elif args.example == "qty":
        sys.stdout.write(qty(args.count))
    elif args.example == "json":
        sys.stdout.write(json(args.count))
    elif args.example == "html":
        sys.stdout.write(html(args.count))
    elif args.example == "format":
        sys.stdout.write(format(args.count))
    elif args.example == "tex":
        sys.stdout.write(tex(args.count))
    elif args.example == "sql":
        sys.stdout.write(sql(args.count))
    elif args.example == "regex":
        sys.stdout.write(regex(args.count))
    elif args.example == "grammar":
        sys.stdout.write(grammar(args.count))
    elif args.example == "args":
        sys.stdout.write(args_example(args.count))
    elif args.example == "tr":
        sys.stdout.write(tr(args.count))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
