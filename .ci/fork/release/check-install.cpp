// Compiled and run with a new install (build-windows.ps1): does the program
// share its C runtime with c++.dll?
#include <cstdio>
#include <exception>
#include <print>
#include <stdexcept>
#include <string>

int main() {
  std::exception_ptr current;
  try {
    throw std::runtime_error("x");
  } catch (...) {
    // c++.dll reads the current exception from its C runtime.
    current = std::current_exception();
  }
  if (!current) {
    std::puts("std::current_exception() is null in a handler: c++.dll has a C "
              "runtime of its own");
    return 1;
  }
  try {
    std::rethrow_exception(current);
  } catch (const std::exception &e) {
    if (e.what() != std::string("x"))
      return 1;
  }
  std::println("libc++ works");
  return 0;
}
