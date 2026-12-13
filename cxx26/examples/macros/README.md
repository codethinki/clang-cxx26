# Expression-macro examples

Eleven example macros (user code, P4380 `__macro` / `name!(...)`) and the
shared helper header `include/macro_kit.h`. C++29 only; the fork's clang and
libc++ are required.

## Building

    cmake -S cxx26/examples/macros -B build-examples -G Ninja \
          -DCMAKE_CXX_COMPILER=$HOME/.local/opt/clang-cxx29-local/bin/clang++
    nice ninja -C build-examples -j6
    ctest --test-dir build-examples

Lyra (command-line parsing) is fetched at a pinned commit; nothing third-party
is committed.

## Examples

| Macro | Modelled on | Produces | Demo command |
| --- | --- | --- | --- |
| `bitflags!` | Rust `bitflags!` | a flag-set struct with `\| & ^ ~`, `contains`, constants and a `std::formatter` (`bitflags.h`) | `demo_bitflags` |
| `qty!` | `mp-units` / `std::chrono` literals | a `units::quantity<units::dim<L,M,T>>` whose value is computed in SI by the macro, with unit hover and completion (`qty.h`) | `demo_qty` |
| (the rest are added as each example lands) | | | |

`demo/hello_kit.cpp` is the smoke test of `macro_kit`.
