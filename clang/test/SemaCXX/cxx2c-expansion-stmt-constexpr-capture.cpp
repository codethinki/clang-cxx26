// RUN: %clang_cc1 -std=c++26 -fsyntax-only -verify %s

struct view { int n; };
constexpr int get(const view &v) { return v.n; }

// The rules for captures are the ones outside of an expansion statement:
// naming a constexpr variable is only a capture if it is an odr-use.
void not_an_odr_use() {
  template for (constexpr int i : {3, 4}) {
    constexpr view v{i};
    auto none = [] { return v.n + i; };
    static_assert(none() == 2 * i);
    auto by_default = [=] { return v.n + i; };
    static_assert(sizeof(by_default) == 1);
    auto generic = [](auto x) { return v.n + i + x; };
    static_assert(generic(1) == 2 * i + 1);
  }
}

void odr_use() {
  template for (constexpr int i : {3, 4}) {
    constexpr view v{i};
    constexpr auto by_copy = [v] { return get(v); };
    static_assert(by_copy() == i && sizeof(by_copy) == sizeof(view));
    constexpr auto by_default = [=] { return get(v); };
    static_assert(by_default() == i && sizeof(by_default) == sizeof(view));
    auto by_reference = [&] { return &v; };
    static_assert(sizeof(by_reference) == sizeof(void *));
  }
}

void odr_use_without_capture() {
  template for (constexpr int i : {3}) { // expected-note {{in instantiation of expansion statement requested here}}
    constexpr view v{i};                 // expected-note {{'v' declared here}}
    auto l = [] { // expected-note {{lambda expression begins here}} expected-note 2{{capture 'v' by}} expected-note 2{{default capture by}} expected-note {{while substituting into a lambda expression here}}
      return get(v); // expected-error {{variable 'v' cannot be implicitly captured in a lambda with no capture-default specified}}
    };
  }
}

// An expansion statement within a lambda.
int within_lambda() {
  constexpr view v{3};
  auto l = [v] {
    int r = 0;
    template for (constexpr int i : {1, 2}) {
      r += get(v) + v.n + i;
    }
    return r;
  };
  return l();
}
