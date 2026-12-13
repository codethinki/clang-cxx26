// regex!: a pattern string becomes a matcher written as C++ for that pattern.
#include <cstdio>
#include <string_view>

#include "regex.h"

int main() {
  // Named groups are members of the result, as string_views of the input.
  const auto date = regex!(R"((?<year>\d{4})-(?<month>\d{2})-(?<day>\d{2}))");
  const auto m = date.match("2026-12-13");
  if (!m)
    return 1;
  std::printf("year = %.*s, month = %.*s, day = %.*s (whole = %.*s)\n", static_cast<int>(m->year.size()), m->year.data(),
              static_cast<int>(m->month.size()), m->month.data(), static_cast<int>(m->day.size()), m->day.data(),
              static_cast<int>(m->whole.size()), m->whole.data());

  // search finds the first match; \k<name> repeats a group.
  const auto found = regex!(R"((?<word>\w+) \k<word>)").search("it was the the best");
  std::printf("doubled word: %.*s\n", static_cast<int>(found->word.size()), found->word.data());

  // The matcher is plain C++, so it runs in constant evaluation too.
  static_assert(regex!(R"(^\w+@\w+\.com$)").match("a@b.com").has_value());
  static_assert(!regex!("[^0-9]{2,3}").match("x1").has_value());

  return m->year == "2026" && m->month == "12" && m->day == "13" && found->word == "the" ? 0 : 1;
}
