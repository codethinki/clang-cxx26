// format! and println!: names in the braces of a format string.
#include <cstdio>
#include <string>

#include "format.h"

struct user {
  std::string name;
};

int main() {
  std::string name = "Ann";
  double total = 12.5;
  int count = 3;
  user u{"Bo"};

  // A name in braces is the variable of that name, or a member path.
  const std::string line = format!("Hello {name}, you owe {total:.2f} ({count} items), {u.name}");
  std::puts(line.c_str());

  // Positional and named arguments are evaluated once, however often they
  // are used; a named argument wins over a variable of the same name.
  int calls = 0;
  auto next = [&] { return ++calls; };
  const std::string twice = format!("{0}{0} {n}{n}", next(), n = next());
  std::puts(twice.c_str());

  // println! is the same rewriting, printed.
  println!("{name} has {count} new {kind}", kind = "mails");

  return line == "Hello Ann, you owe 12.50 (3 items), Bo" && twice == "11 22" && calls == 2 ? 0 : 1;
}
