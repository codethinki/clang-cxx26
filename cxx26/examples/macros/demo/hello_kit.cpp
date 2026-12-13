// Smoke test of macro_kit: a macro reads a dashed name from its tokens and
// the program prints it.
#include <meta>
#include <cstdio>
#include <string>

#include "macro_kit.h"

__macro dashed_name(std::meta::token_sequence ts) {
  std::string name;
  macro_kit::read_dashed_name(ts, 0, name);
  return ^^{ \(std::meta::tokenize(macro_kit::quote(name))) };
}

int main() {
  std::puts(dashed_name!(aria-label));
  return 0;
}
