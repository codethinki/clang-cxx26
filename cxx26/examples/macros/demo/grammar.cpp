// grammar!: a calculator parser from the grammar written in the source, and an
// evaluator that walks the parse tree it makes.
#include <cstdio>
#include <string>
#include <string_view>
#include <variant>

#include "grammar.h"

grammar!(calc {
  expr   = term (("+" / "-") term)*;
  term   = factor (("*" / "/") factor)*;
  factor = number / "(" expr ")";
  number = ['0'-'9']+;
});

double eval(const calc::expr& e);

double eval(const calc::number& n) { return std::stod(std::string(n.text)); }

double eval(const calc::factor& f) {
  if (const auto* n = std::get_if<0>(&f.value))
    return eval(*n);
  return eval(*std::get<1>(std::get<1>(f.value)));
}

double eval(const calc::term& t) {
  double v = eval(*std::get<0>(t.value));
  for (const auto& [op, rhs] : std::get<1>(t.value))
    v = op.index() == 0 ? v * eval(*rhs) : v / eval(*rhs);
  return v;
}

double eval(const calc::expr& e) {
  double v = eval(*std::get<0>(e.value));
  for (const auto& [op, rhs] : std::get<1>(e.value))
    v = op.index() == 0 ? v + eval(*rhs) : v - eval(*rhs);
  return v;
}

int main() {
  struct { std::string_view text; double value; } cases[] = {
      {"1+2*3", 7}, {"(1+2)*3", 9}, {"10/4-1", 1.5}, {"2*(3+4)*5", 70}, {"42", 42},
  };
  int failures = 0;
  for (const auto& c : cases) {
    auto parsed = calc::parse_expr(c.text);
    if (!parsed) {
      std::printf("%.*s: no parse\n", static_cast<int>(c.text.size()), c.text.data());
      ++failures;
      continue;
    }
    const double v = eval(*parsed);
    std::printf("%.*s = %g\n", static_cast<int>(c.text.size()), c.text.data(), v);
    failures += v != c.value;
  }
  // Input the grammar does not describe, or only partly: no result.
  for (std::string_view bad : {"1+", "", "1 + 2", "(1", "1+2)"}) {
    const bool parsed = calc::parse_expr(bad).has_value();
    std::printf("\"%.*s\": %s\n", static_cast<int>(bad.size()), bad.data(), parsed ? "parsed" : "no parse");
    failures += parsed;
  }
  return failures != 0;
}
