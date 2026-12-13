// bitflags!: a flag-set type declared in one line, printed with std::format.
#include <cstdint>
#include <cstdio>
#include <format>
#include <string>

#include "bitflags.h"

bitflags!(permissions : std::uint8_t {
  read = 1 << 0,
  write = 1 << 1,
  exec = 1 << 2,
  all = read | write | exec,
});

namespace app {
bitflags!(style : unsigned { bold = 1, italic = 2, underline = 4 });
}

int main() {
  permissions p = permissions::read | permissions::exec;
  std::puts(std::format("p = {}", p).c_str());
  std::puts(std::format("all = {}", permissions::all).c_str());
  std::puts(std::format("~p = {}", ~p).c_str());
  std::puts(std::format("none = {}", permissions{}).c_str());
  std::puts(std::format("unknown bit = {}", permissions{0x81}).c_str());
  std::puts(std::format("style = {}", app::style::bold | app::style::underline).c_str());

  if (!p.contains(permissions::read) || p.contains(permissions::write) ||
      ~p != permissions::write)
    return 1;
  return 0;
}
