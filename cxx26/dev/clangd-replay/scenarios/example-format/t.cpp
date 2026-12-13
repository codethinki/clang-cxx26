#include <format.h>
#include <string>
std::string name = "Ann";
int count = 3;
auto ok = format!("{name} has {count} new {kind}", kind = "mails");
auto bad = format!("a { b");
auto in_arg = format!("{} ", cou);
auto in_named = format!("{n}", n = cou);
#define ID(x) (x)
auto wrapped = ID(format!("{n}", n = 1));
auto unused = format!("x", 1);
