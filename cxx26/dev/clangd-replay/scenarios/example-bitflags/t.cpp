#include <bitflags.h>

bitflags!(permissions : std::uint8_t { read = 1 << 0, write = 1 << 1, exec = 1 << 2, all = read | write | exec, });

constexpr permissions rw = permissions::read | permissions::write;
static_assert(rw.contains(permissions::write));
static_assert((~permissions::read) == (permissions::write | permissions::exec));
