//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03 || c++11 || c++14 || c++17 || c++20 || c++23 || c++26

// ADDITIONAL_COMPILE_FLAGS: -I %{libcxx-dir}/../cxx26/examples/macros/include

// RUN: %{build}
// RUN: %{exec} %t.exe

// html!: HTML markup written as C++ tokens becomes a std::string; the fixed
// markup is escaped and folded at compile time, holes are escaped when they
// run (cxx26/examples/macros/include/html.h).

#include <cstdio>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

#include "html.h"

// ---------------------------------------------------- the produced types ----

static_assert(std::is_same_v<decltype(html!(<br/>)), std::string>);
static_assert(std::is_same_v<decltype(html!()), std::string>);
static_assert(std::is_same_v<decltype(html!(<p>"x"</p>)), std::string>);

// ------------------------------------------------------ the support tables ----

static_assert(html_lib::tags.size() >= 34);
static_assert(html_lib::tag::br.is_void && html_lib::tag::input.is_void);
static_assert(!html_lib::tag::div.is_void && html_lib::tag::div.name == "div");
static_assert(html_lib::attrs.size() == 28);

int failures = 0;
void check(bool ok, const char* what) {
  if (!ok) {
    std::fprintf(stderr, "FAILED: %s\n", what);
    ++failures;
  }
}
#define CHECK(c) check((c), #c)

int counter = 0;
int next() { return ++counter; }

int main(int, char**) {
  std::string name = "Ann & Bob";
  std::vector<int> items{1, 2};

  // The list, with a hole in an attribute and one in the text, a text with an
  // apostrophe, and a void element.
  CHECK(html!(<ul class="items" data-count={ items.size() }><li>"Tom's page"</li><li class="active">{ name }</li><br/></ul>) ==
        R"(<ul class="items" data-count="2"><li>Tom&#39;s page</li><li class="active">Ann &amp; Bob</li><br></ul>)");

  // Text is always escaped.
  CHECK(html!(<p>"&amp;"</p>) == "<p>&amp;amp;</p>");
  CHECK(html!(<p>"<b>\"q\"</b>"</p>) == "<p>&lt;b&gt;&quot;q&quot;&lt;/b&gt;</p>");

  // An attribute hole is escaped too.
  std::string url = "a?b=1&c=\"2\"";
  CHECK(html!(<a href={ url }>"x"</a>) == R"(<a href="a?b=1&amp;c=&quot;2&quot;">x</a>)");

  // Boolean attributes, dashed names, class and for (C++ keywords).
  CHECK(html!(<input type="checkbox" disabled/>) == R"(<input type="checkbox" disabled>)");
  CHECK(html!(<div data-id="7" aria-label="L"></div>) == R"(<div data-id="7" aria-label="L"></div>)");
  CHECK(html!(<label for="n" class="c">"N"</label>) == R"(<label for="n" class="c">N</label>)");

  // Non-ASCII text passes through; the empty invocation is the empty string.
  CHECK(html!(<p>"Größe ✓"</p>) == "<p>Größe ✓</p>");
  CHECK(html!().empty());

  // Adjacent text literals are one text; text and holes mix; several roots.
  CHECK(html!(<p>"a" "b" "c"</p>) == "<p>abc</p>");
  int n = 3;
  CHECK(html!(<p>"Total: " { n } " items"</p>) == "<p>Total: 3 items</p>");
  CHECK(html!(<br/><hr/>"x") == "<br><hr>x");
  CHECK(html!(<p>"a"</p><p>"b"</p>) == "<p>a</p><p>b</p>");

  // A void element with or without the slash; an empty non-void element with
  // the slash is an element with no content.
  CHECK(html!(<br>) == "<br>");
  CHECK(html!(<img src="a.png" alt="A">) == R"(<img src="a.png" alt="A">)");
  CHECK(html!(<div/>) == "<div></div>");

  // Each hole is evaluated once, in order, and its tokens are the user's: a
  // call, a comparison with '<', braces inside the hole.
  counter = 0;
  CHECK(html!(<p>{ next() }{ next() }</p><p id={ next() }></p>) == R"(<p>12</p><p id="3"></p>)");
  CHECK(counter == 3);
  CHECK(html!(<p>{ n < 5 }{ std::vector<int>{1, 2, 3}.size() }</p>) == "<p>true3</p>");
  CHECK(html!(<p>{ "<" }</p>) == "<p>&lt;</p>");
  // A nested html! is a hole like any other (and is escaped).
  CHECK(html!(<div>{ html!(<br/>) }</div>) == "<div>&lt;br&gt;</div>");

  // append_escaped formats with std::format("{}") and escapes the result.
  std::string out = ">";
  html_lib::append_escaped(out, std::string_view("<&'\""));
  html_lib::append_escaped(out, 42);
  CHECK(out == ">&lt;&amp;&#39;&quot;42");

  // The tables.
  CHECK(html_lib::tags.size() == 34);
  CHECK(html_lib::tags[0].name == "html");

  return failures == 0 ? 0 : 1;
}
