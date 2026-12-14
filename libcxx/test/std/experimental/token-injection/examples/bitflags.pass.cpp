//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03 || c++11 || c++14 || c++17 || c++20 || c++23 || c++26

// ADDITIONAL_COMPILE_FLAGS: -I %{libcxx-dir}/../cxx26/examples/macros/include

// RUN: %{build}
// RUN: %{exec} %t.exe

// bitflags!: a declaration macro that defines a flag-set type
// (cxx26/examples/macros/include/bitflags.h).

#include <cstdint>
#include <cstdio>
#include <format>
#include <string>
#include <type_traits>

#include "bitflags.h"

bitflags!(permissions : std::uint8_t {
  read = 1 << 0,
  write = 1 << 1,
  exec = 1 << 2,
  all = read | write | exec,
});

// No flags at all is a valid, empty set.
bitflags!(nothing : std::uint8_t {});

// A declaration macro works inside a namespace, on another underlying type,
// with a value that is not a power of two, and without a trailing comma.
namespace app {
bitflags!(mode : unsigned { a = 1, b = 2, c = 3 });
}

bitflags!(wide : std::uint64_t { low = 1ull << 0, high = 1ull << 63 });

// ---------------------------------------------------- the generated type ----

static_assert(sizeof(permissions) == 1);
static_assert(std::is_same_v<permissions::underlying_type, std::uint8_t>);
static_assert(std::is_same_v<decltype(permissions::read), const permissions>);
static_assert(std::is_same_v<decltype(permissions{}.bits()), std::uint8_t>);
static_assert(sizeof(wide) == 8);
static_assert(std::is_same_v<wide::underlying_type, std::uint64_t>);
static_assert(std::is_same_v<app::mode::underlying_type, unsigned>);

// Flags are constants of the type, usable in constant expressions.
static_assert(permissions::read.bits() == 1);
static_assert(permissions::write.bits() == 2);
static_assert(permissions::exec.bits() == 4);
static_assert(permissions::all.bits() == 7);
static_assert(permissions{}.empty());
static_assert(!permissions::read.empty());
static_assert(wide::high.bits() == 1ull << 63);
static_assert(app::mode::c.bits() == 3);

static_assert((permissions::read | permissions::write).contains(permissions::write));
static_assert(!permissions::read.contains(permissions::exec));
static_assert(permissions::all.contains(permissions::read | permissions::exec));
static_assert(permissions::all.contains(permissions{}));

static_assert((~permissions::read) == (permissions::write | permissions::exec));
static_assert((permissions::all & permissions::write) == permissions::write);
static_assert((permissions::read ^ permissions::all) == (permissions::write | permissions::exec));
static_assert(~permissions{} == permissions::all);
static_assert(~permissions::all == permissions{});
// '~' is masked to the single-bit flags: bit 3 is no flag of nothing, and
// 'c = 3' is not single-bit, so only a and b count.
static_assert(~app::mode::a == app::mode::b);
static_assert(~nothing{} == nothing{});
static_assert(~wide{} == (wide::low | wide::high));

static_assert(permissions::read != permissions::write);
static_assert(permissions::read == permissions{1});

// A value is evaluated inside the generated type, whose own helper names do
// not hide the user's: an outer mask_2 is the user's 64 (not the running mask
// of the first two flags, 3), and a user namespace member named bitflags_lib
// does not capture the generated code's support calls.
namespace hygiene {
constexpr int mask_2 = 64;
bitflags!(named_like_mask : std::uint8_t { a = 1, c = 2, b = mask_2 });
} // namespace hygiene
static_assert(hygiene::named_like_mask::b.bits() == 64);

namespace hijack {
namespace bitflags_lib {}
bitflags!(shadowed : std::uint8_t { x = 1, y = 2 });
} // namespace hijack
static_assert(hijack::shadowed::y.bits() == 2);

consteval bool compound() {
  permissions p;
  p |= permissions::read;
  p |= permissions::exec;
  p &= ~permissions::read;
  p ^= permissions::write;
  return p == (permissions::write | permissions::exec);
}
static_assert(compound());

// ------------------------------------------------------------- run time ----

int failures = 0;
void check(bool ok, const char* what) {
  if (!ok) {
    std::fprintf(stderr, "FAILED: %s\n", what);
    ++failures;
  }
}
#define CHECK(c) check((c), #c)

int main(int, char**) {
  CHECK((permissions::read | permissions::write).contains(permissions::write));
  CHECK(!permissions::read.contains(permissions::exec));
  CHECK((~permissions::read) == (permissions::write | permissions::exec));

  CHECK(std::format("{}", permissions::read | permissions::exec) == "read | exec");
  CHECK(std::format("{}", permissions::all) == "read | write | exec");
  CHECK(std::format("{}", permissions{}) == "(empty)");
  CHECK(std::format("{}", permissions::write) == "write");
  CHECK(std::format("{}", nothing{}) == "(empty)");
  CHECK(std::format("{}", wide::low | wide::high) == "low | high");

  // Bits that are no flag print as hex after the flags.
  CHECK(std::format("{}", permissions{0x81}) == "read | 0x80");
  CHECK(std::format("{}", permissions{0x80}) == "0x80");
  CHECK(std::format("{}", app::mode{4}) == "0x4");
  CHECK(std::format("{}", app::mode::c) == "a | b");
  CHECK(std::format("{} and {}", permissions::read, permissions::exec) == "read and exec");

  return failures;
}
