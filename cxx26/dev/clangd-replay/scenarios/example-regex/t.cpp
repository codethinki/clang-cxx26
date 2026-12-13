#include <regex.h>
#include <optional>
#include <string_view>
void find() {
  auto m = regex!(R"((?<year>\d{4})-(?<month>\d{2})-(?<day>\d{2}))").match("2026-12-13");
  auto y = m->year;
}
auto bad = regex!("(ab");
auto typo = regex!(R"((?<year>a)\k<yeer>)");
auto dup = regex!(R"((?<y>a)(?<y>b))");
#define ID(x) (x)
auto wrapped = ID(regex!(R"((?<n>\d+))")).search("a1");
