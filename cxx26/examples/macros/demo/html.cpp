// html!: HTML markup written as C++ tokens becomes a std::string.
#include <cstdio>
#include <string>
#include <vector>

#include "html.h"

int main() {
  std::string name = "Ann & Bob";
  std::vector<int> items{1, 2};

  // Text and attribute values are string literals (text is escaped), { ... }
  // is a hole whose value is formatted and escaped when it runs. The fixed
  // markup is escaped and folded while the macro runs.
  const std::string page = html!(
    <ul class="items" data-count={ items.size() }>
      <li>"Tom's page"</li>
      <li class="active">{ name }</li>
      <br/>
    </ul>);
  std::printf("%s\n", page.c_str());

  const std::string form = html!(
    <form action="/go" method="post">
      <label for="n">"Name"</label>
      <input type="text" name="n" placeholder={ name } disabled/>
    </form>);
  std::printf("%s\n", form.c_str());

  return page == R"(<ul class="items" data-count="2"><li>Tom&#39;s page</li><li class="active">Ann &amp; Bob</li><br></ul>)"
             ? 0
             : 1;
}
