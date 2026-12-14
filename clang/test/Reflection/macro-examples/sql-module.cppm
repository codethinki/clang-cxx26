// RUN: rm -rf %t && mkdir -p %t && split-file %s %t
// RUN: %clang -std=c++29 -nostdinc++ -isystem %S/../../../../libcxx/include -idirafter %S/../../../../build-libcxx/include/c++/v1 -I %S/../../../../cxx26/examples/macros/include --precompile -o %t/shopq-schema.pcm -x c++-module %t/schema.cppm
// RUN: %clang -std=c++29 -nostdinc++ -isystem %S/../../../../libcxx/include -idirafter %S/../../../../build-libcxx/include/c++/v1 -I %S/../../../../cxx26/examples/macros/include --precompile -fmodule-file=shopq:schema=%t/shopq-schema.pcm -o %t/shopq.pcm -x c++-module %t/shopq.cppm
// RUN: %clang -std=c++29 -nostdinc++ -isystem %S/../../../../libcxx/include -idirafter %S/../../../../build-libcxx/include/c++/v1 -I %S/../../../../cxx26/examples/macros/include -fsyntax-only -Werror -fmodule-file=shopq:schema=%t/shopq-schema.pcm -fmodule-file=shopq=%t/shopq.pcm %t/importer.cpp

// sql! inside a named module: the schema is an exported partition, the module
// exports a function built from a sql! query, and an importer calls it.

//--- schema.cppm
module;
#include <string>
export module shopq:schema;
export namespace shop {
struct users {
  std::string name;
  int age;
  std::string email;
};
} // namespace shop

//--- shopq.cppm
module;
#include <sql.h>
#include <span>
#include <string>
#include <tuple>
#include <vector>
export module shopq;
export import :schema;
export std::vector<std::tuple<std::string, int>> adults(std::span<const shop::users> rows) {
  auto query = sql!<^^shop>(SELECT name, age FROM users WHERE age > 17);
  return query.run(rows);
}

//--- importer.cpp
#include <span>
#include <string>
#include <tuple>
#include <vector>
import shopq;

std::size_t count(const std::vector<shop::users>& all) {
  return adults(all).size();
}
