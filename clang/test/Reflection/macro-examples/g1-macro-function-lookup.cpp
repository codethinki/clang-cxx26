// RUN: %clang -std=c++29 -nostdinc++ -isystem %S/../../../../libcxx/include -idirafter %S/../../../../build-libcxx/include/c++/v1 -fsyntax-only -Xclang -verify %s

// G1: an expression macro and a function of the same name coexist in one
// lookup. An invocation 'name!(...)' keeps the macros the lookup found; a
// call 'name(...)' (and any other use of the name) keeps the other
// declarations, with the functions argument-dependent lookup adds. A macro is
// never a candidate of such a call, even one found by argument-dependent
// lookup. An error remains when the kept set is empty.

#include <format>
#include <meta>
#include <string>

__macro format(std::meta::token_sequence ts) {
  return ^^{ std::format(\(ts)) };
}

// The global macro and std::format, made visible by a using-directive.
namespace with_using {
using namespace std;
std::string a(int n) { return format!("{}", n); }
std::string b(int n) { return format("{}", n); }
// At the start of a statement the name is classified before the call.
void b2(std::string &r, int n) { format("{}", n).swap(r); }
template <class T> std::string b3(T n) { return format("{}", n); }
template std::string b3(int);
} // namespace with_using

// Only the macro is found by ordinary lookup; argument-dependent lookup finds
// std::format.
std::string c(std::string s) { return format("{}", s); }
std::string d(std::string s) { return format!("{}", s); }
void c2(std::string &r, std::string s) { format("{}", s).swap(r); }
template <class S> std::string c3(S s) { return format("{}", s); }
template std::string c3(std::string);

// A macro found by argument-dependent lookup is not a candidate ...
namespace adl {
struct T {};
__macro pick(std::meta::token_sequence ts);
int pick(T, int);
} // namespace adl
int e() { return pick(adl::T{}, 1); }

// ... not even when it would be the better match.
namespace adl2 {
struct U {};
__macro near(U u, int x) { return ^^{ 1 }; }
constexpr int near(U, long) { return 2; }
} // namespace adl2
static_assert(near(adl2::U{}, 1) == 2);

// A qualified name (no argument-dependent lookup), where the macro would be
// the better match.
namespace lib {
__macro twice(int x) { return ^^{ 2 * \(x) }; }
constexpr int twice(long n) { return 3 * n; }
template <class T> __macro tw(T x) { return ^^{ 2 * \(x) }; }
template <class T> constexpr int tw(T n) { return 3 * n; }
} // namespace lib
static_assert(lib::twice!(2) == 4);
static_assert(lib::twice(2) == 6);
static_assert(lib::tw!<int>(2) == 4);
static_assert(lib::tw<int>(2) == 6);
constexpr int (*twice_fn)(long) = &lib::twice;
static_assert(twice_fn(2) == 6);
void q() { lib::twice(2); }

// Members: an invocation keeps the member macros. (A plain member call is not
// filtered yet.)
struct M {
  int x;
  __macro m(this M const &s, int y) { return ^^{ \(s).x + \(y) }; }
  constexpr int m(long y) const { return x * y; }
  constexpr int f() const { return m!(1); }
};
static_assert(M{5}.m!(1) == 6);
static_assert(M{5}.f() == 6);

// The kept set is empty.
int nomacro(int); // expected-note {{declared here}}
int f = nomacro!(); // expected-error {{'nomacro' is not an expression macro}}

__macro onlymacro(std::meta::token_sequence ts) { return ^^{ 0 }; }
int g = onlymacro(1); // expected-error {{'onlymacro' is an expression macro and must be invoked as onlymacro!(...)}}
void g2() { onlymacro(1); } // expected-error {{'onlymacro' is an expression macro and must be invoked as onlymacro!(...)}}
int g3 = ::onlymacro(1); // expected-error {{'onlymacro' is an expression macro and must be invoked as onlymacro!(...)}}

// Ordinary lookup finds nothing and argument-dependent lookup only a macro.
namespace adl_only {
struct T {};
__macro pick_only(T t) { return ^^{ 0 }; }
} // namespace adl_only
int h = pick_only(adl_only::T{}); // expected-error {{'pick_only' is an expression macro and must be invoked as pick_only!(...)}}
void h2() { pick_only(adl_only::T{}); } // expected-error {{'pick_only' is an expression macro and must be invoked as pick_only!(...)}}
