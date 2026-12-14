// The run cases of args! (include/args.h) against the real Lyra: the
// design's `cli` block, parsed from several command lines.

#include <lyra/lyra.hpp>

#include <cstdio>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

#include "args.h"

args!(cli {
  -v --verbose             "Print more output";
  -n --count <N: int> = 3  "How many times";
  --dry-run                "Do nothing";
  <input: std::string>     "Input file";
});

// With no positional argument, Lyra rejects an unknown flag by name.
args!(flags_only {
  -v --verbose             "Print more output";
});

// A block with nothing in it.
args!(none {});

// A '>=' joins the end of the type with the '=' of the default; a nested
// template type ends at the '>>' that closes both.
args!(joined {
  --level <L: int>= 4      "Joined '>='";
  --items <v: std::vector<int>> "Nested type";
  --label <s: std::string>= "none" "Joined after a name";
});

static int failures = 0;

#define CHECK(cond)                                                            \
  do {                                                                         \
    if (!(cond)) {                                                             \
      std::printf("FAIL line %d: %s\n", __LINE__, #cond);                      \
      ++failures;                                                              \
    }                                                                          \
  } while (0)

static bool throws_runtime_error(int argc, const char* const* argv) {
  try {
    (void)cli::parse(argc, argv);
  } catch (const std::runtime_error&) {
    return true;
  }
  return false;
}

int main() {
  {
    const char* a1[] = {"prog", "-v", "--count", "5", "in.txt"};
    auto o = cli::parse(5, a1);
    CHECK(o.verbose == true);
    CHECK(o.count == 5);
    CHECK(o.dry_run == false);
    CHECK(o.input == "in.txt");
  }
  {
    const char* a[] = {"prog", "in.txt"};
    auto o = cli::parse(2, a);
    CHECK(o.verbose == false);
    CHECK(o.count == 3);
    CHECK(o.input == "in.txt");
  }
  {
    const char* a[] = {"prog", "--dry-run", "in.txt"};
    auto o = cli::parse(3, a);
    CHECK(o.dry_run == true);
    CHECK(o.verbose == false);
  }
  {
    const char* a[] = {"prog", "-n", "7", "in.txt"};
    CHECK(cli::parse(4, a).count == 7);
  }
  {
    const char* a[] = {"prog", "--bogus", "in.txt"};
    CHECK(throws_runtime_error(3, a));
  }
  {
    // The message is Lyra's own. (Lyra's positional argument takes
    // "--bogus" as its value, so it is the second token it rejects.)
    const char* a[] = {"prog", "--bogus", "in.txt"};
    std::string message;
    try {
      (void)cli::parse(3, a);
    } catch (const std::runtime_error& e) {
      message = e.what();
    }
    CHECK(message.find("Unrecognized token") != std::string::npos);
    CHECK(message.find("in.txt") != std::string::npos);
    // ... which also means that "--bogus" alone is a valid input.
    const char* alone[] = {"prog", "--bogus"};
    CHECK(cli::parse(2, alone).input == "--bogus");
  }
  {
    const char* a[] = {"prog", "--bogus"};
    std::string message;
    try {
      (void)flags_only::parse(2, a);
    } catch (const std::runtime_error& e) {
      message = e.what();
    }
    CHECK(message.find("--bogus") != std::string::npos);
  }
  {
    const std::string usage = cli::help();
    CHECK(usage.find("--verbose") != std::string::npos);
    CHECK(usage.find("Print more output") != std::string::npos);
    CHECK(usage.find("--dry-run") != std::string::npos);
    CHECK(usage.find("<input>") != std::string::npos);
  }
  {
    // The empty block: no members, and the program name alone parses.
    static_assert(std::is_empty_v<none::options>);
    const char* a[] = {"prog"};
    (void)none::parse(1, a);
    const char* extra[] = {"prog", "x"};
    bool threw = false;
    try {
      (void)none::parse(2, extra);
    } catch (const std::runtime_error&) {
      threw = true;
    }
    CHECK(threw);
    CHECK(none::help().find("--verbose") == std::string::npos);
  }
  {
    // A '>=' and a nested type.
    const char* a[] = {"prog", "--items", "9", "--label", "x"};
    auto o = joined::parse(5, a);
    CHECK(o.level == 4);
    CHECK(o.items.size() == 1 && o.items[0] == 9);
    CHECK(o.label == "x");
    const char* none_given[] = {"prog"};
    CHECK(joined::parse(1, none_given).label == "none");
    static_assert(std::is_same_v<decltype(joined::options::items), std::vector<int>>);
  }
  std::printf(failures == 0 ? "args_test: ok\n" : "args_test: %d failures\n", failures);
  return failures == 0 ? 0 : 1;
}
