// args!: a command line written as tokens becomes a struct of the parsed
// values, a parse function and a usage text, built on Lyra.
#include <lyra/lyra.hpp>

#include <cstdio>
#include <stdexcept>
#include <string>

#include "args.h"

args!(cli {
  -v --verbose             "Print more output";
  -n --count <N: int> = 3  "How many times";
  --dry-run                "Do nothing";
  <input: std::string>     "Input file";
});

int main() {
  const char* line[] = {"prog", "-v", "--count", "2", "--dry-run", "in.txt"};
  cli::options o = cli::parse(6, line);
  std::printf("verbose=%d count=%d dry_run=%d input=%s\n", o.verbose, o.count, o.dry_run, o.input.c_str());
  for (int i = 0; i < o.count; ++i)
    std::printf("%s%s\n", o.dry_run ? "would process " : "processing ", o.input.c_str());

  std::printf("%s", cli::help().c_str());

  // A flag the block does not declare is Lyra's error, thrown.
  const char* bad[] = {"prog", "--bogus", "in.txt"};
  try {
    (void)cli::parse(3, bad);
    return 1;
  } catch (const std::runtime_error& e) {
    std::printf("error: %s\n", e.what());
  }
  return o.verbose && o.count == 2 && o.dry_run && o.input == "in.txt" ? 0 : 1;
}
