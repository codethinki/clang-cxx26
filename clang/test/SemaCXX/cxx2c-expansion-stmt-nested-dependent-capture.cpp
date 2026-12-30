// RUN: %clang_cc1 -std=c++26 -fsyntax-only -verify %s

// The inner expansion statement is expanded while the template is parsed, and
// it is instantiated again with each element of the outer one. The type of K is
// still dependent then, so a lambda must not try to capture K yet.

template <class T> constexpr int withoutCapture() {
  int Sum = 0;
  template for (constexpr T K : {1, 2}) {
    template for (constexpr int J : {1, 2}) {
      Sum += [] { return K * J; }();
      Sum += [](auto X) { return X * K * J; }(1);
      Sum += [] { return [] { return K * J; }(); }();
      Sum += []() noexcept(K > 0) -> decltype(K * J) { return K * J; }();
      [] { static_assert(K * J > 0); }();
    }
  }
  return Sum;
}
static_assert(withoutCapture<int>() == 4 * 9);
static_assert(withoutCapture<long>() == 4 * 9);

template <class T> constexpr int withCapture() {
  int Sum = 0;
  template for (T K : {1, 2}) {
    T Local = K;
    template for (constexpr int J : {1, 2}) {
      Sum += [&] { return K * J; }();
      Sum += [=] { return Local * J; }();
      Sum += [Local] { return Local; }() * J;
      auto ByCopy = [=] { return K * J; };
      static_assert(sizeof(ByCopy) == sizeof(T));
    }
  }
  return Sum;
}
static_assert(withCapture<int>() == 3 * 9);

template <class T> constexpr int threeStatements() {
  int Sum = 0;
  template for (constexpr T K : {1, 2}) {
    constexpr T M = K;
    template for (constexpr auto J : {T(1), T(2)}) {
      template for (constexpr T L : {1, 3}) {
        Sum += [] { return M * J * L; }();
      }
    }
  }
  return Sum;
}
static_assert(threeStatements<int>() == 36);

constexpr int abbreviated(auto X) {
  int Sum = 0;
  template for (constexpr decltype(X) K : {1, 2}) {
    template for (constexpr int J : {1, 2}) { Sum += [] { return K * J; }(); }
  }
  return Sum;
}
static_assert(abbreviated(1) == 9);

// An odr-use is still diagnosed in the instantiation.
struct View {
  int Value;
};
constexpr int get(const View &V) { return V.Value; }
template <class T> constexpr int odrUse() {
  int Sum = 0;
  template for (constexpr T K : {T{1}}) { // expected-note {{'K' declared here}} \
                                          // expected-note {{in instantiation of expansion statement requested here}}
    template for (constexpr int J : {1}) { // expected-note {{in instantiation of expansion statement requested here}}
      Sum += [] { return get(K) * J; }(); // expected-error {{variable 'K' cannot be implicitly captured in a lambda with no capture-default specified}} \
                                          // expected-note 1+{{lambda expression}} expected-note 2{{capture 'K' by}} expected-note 2{{default capture by}}
    }
  }
  return Sum;
}
template int odrUse<View>(); // expected-note {{in instantiation of function template specialization 'odrUse<View>' requested here}}
