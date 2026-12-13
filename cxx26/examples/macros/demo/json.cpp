// json!: JSON-like tokens become a typed value; json_lib::dump writes it back.
#include <cstdio>
#include <string>
#include <type_traits>

#include "json.h"

int main() {
  std::string cert_path = "/etc/c.pem";
  int base = 40;

  // Objects are structs generated for this invocation, arrays are std::array
  // (one element type) or std::tuple, anything else is a C++ expression.
  auto cfg = json!({
    "port": 8080,
    "hosts": ["alpha", "beta"],
    "tls": { "enabled": true, "cert": cert_path },
    "content-type": "text/html",
    "answer": base + 2,
    "mixed": [1, "a", null]
  });

  // Each value has its own type; '-' in a key became '_' in the member.
  static_assert(std::is_same_v<decltype(cfg.port), std::int64_t>);
  static_assert(std::is_same_v<decltype(cfg.tls.cert), std::string>);
  std::printf("port = %lld, first host = %.*s, content type = %.*s\n", static_cast<long long>(cfg.port),
              static_cast<int>(cfg.hosts[0].size()), cfg.hosts[0].data(),
              static_cast<int>(cfg.content_type.size()), cfg.content_type.data());

  // dump goes over the members by reflection and uses each member's key.
  const std::string text = json_lib::dump(cfg);
  std::printf("%s\n", text.c_str());
  return text == R"({"port":8080,"hosts":["alpha","beta"],"tls":{"enabled":true,"cert":"/etc/c.pem"},)"
                 R"("content-type":"text/html","answer":42,"mixed":[1,"a",null]})"
             ? 0
             : 1;
}
