//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17, c++20, c++23

// The functions of [meta.reflection.traits] have the result of the type trait
// with the same meaning. They throw for an operand that is no type and for a
// type that the trait does not allow, for example an incomplete class.

#include <meta>
#include <stdfloat>
#include <type_traits>

// clang-format does not know splices and breaks lists of reflections.
// clang-format off

using namespace std::meta;

struct Incomplete;
union IncompleteUnion;
enum class Enum : short { a };
struct Empty {};
struct Final final {
  int i;
};
struct Polymorphic {
  virtual ~Polymorphic();
};
struct Abstract {
  virtual void f() = 0;
};
struct Derived : Empty {
  Derived(int) noexcept;
  Derived(Derived&&) noexcept(false);
  Derived& operator=(const Derived&) = delete;
  char c;
};
struct Virtual : virtual Empty {
  ~Virtual() noexcept(false);
};
union Union {
  int i;
  Union(const Union&);
};
class Private {
  Private();
  ~Private();
};
template <int N>
struct Template {
  int array[N];
};
template <typename T>
struct Dependent : T {};

namespace ns {}
int variable;
constexpr int constant = 3;

template <typename Function>
consteval info origin(Function function) {
  try {
    function();
  } catch (const exception& e) {
    return e.from();
  }
  return {};
}

#define THROWS(name, ...) static_assert(origin([] { (void)name(__VA_ARGS__); }) == ^^std::meta::name)
#define TEMPLATE_THROWS(name, ...)                                                                                     \
  static_assert(template_of(origin([] { (void)name(__VA_ARGS__); })) == ^^std::meta::name)

// Every function with one operand
#define PREDICATES(X)                                                                                                  \
  X(is_void_type, is_void_v)                                                                                           \
  X(is_null_pointer_type, is_null_pointer_v)                                                                           \
  X(is_integral_type, is_integral_v)                                                                                   \
  X(is_floating_point_type, is_floating_point_v)                                                                       \
  X(is_array_type, is_array_v)                                                                                         \
  X(is_pointer_type, is_pointer_v)                                                                                     \
  X(is_lvalue_reference_type, is_lvalue_reference_v)                                                                   \
  X(is_rvalue_reference_type, is_rvalue_reference_v)                                                                   \
  X(is_member_object_pointer_type, is_member_object_pointer_v)                                                         \
  X(is_member_function_pointer_type, is_member_function_pointer_v)                                                     \
  X(is_enum_type, is_enum_v)                                                                                           \
  X(is_union_type, is_union_v)                                                                                         \
  X(is_class_type, is_class_v)                                                                                         \
  X(is_function_type, is_function_v)                                                                                   \
  X(is_reference_type, is_reference_v)                                                                                 \
  X(is_arithmetic_type, is_arithmetic_v)                                                                               \
  X(is_fundamental_type, is_fundamental_v)                                                                             \
  X(is_object_type, is_object_v)                                                                                       \
  X(is_scalar_type, is_scalar_v)                                                                                       \
  X(is_compound_type, is_compound_v)                                                                                   \
  X(is_member_pointer_type, is_member_pointer_v)                                                                       \
  X(is_const_type, is_const_v)                                                                                         \
  X(is_volatile_type, is_volatile_v)                                                                                   \
  X(is_signed_type, is_signed_v)                                                                                       \
  X(is_unsigned_type, is_unsigned_v)                                                                                   \
  X(is_bounded_array_type, is_bounded_array_v)                                                                         \
  X(is_unbounded_array_type, is_unbounded_array_v)                                                                     \
  X(is_scoped_enum_type, is_scoped_enum_v)                                                                             \
  X(rank, rank_v)                                                                                                      \
  X(extent, extent_v)

#define PREDICATES_OF_COMPLETE_TYPES(X)                                                                                \
  X(is_trivially_copyable_type, is_trivially_copyable_v)                                                               \
  X(is_standard_layout_type, is_standard_layout_v)                                                                     \
  X(is_empty_type, is_empty_v)                                                                                         \
  X(is_polymorphic_type, is_polymorphic_v)                                                                             \
  X(is_abstract_type, is_abstract_v)                                                                                   \
  X(is_final_type, is_final_v)                                                                                         \
  X(is_aggregate_type, is_aggregate_v)                                                                                 \
  X(is_implicit_lifetime_type, is_implicit_lifetime_v)                                                                 \
  X(is_destructible_type, is_destructible_v)                                                                           \
  X(is_trivially_destructible_type, is_trivially_destructible_v)                                                       \
  X(is_nothrow_destructible_type, is_nothrow_destructible_v)                                                           \
  X(has_virtual_destructor, has_virtual_destructor_v)                                                                  \
  X(has_unique_object_representations, has_unique_object_representations_v)                                            \
  X(is_default_constructible_type, is_default_constructible_v)                                                         \
  X(is_copy_constructible_type, is_copy_constructible_v)                                                               \
  X(is_move_constructible_type, is_move_constructible_v)                                                               \
  X(is_trivially_default_constructible_type, is_trivially_default_constructible_v)                                     \
  X(is_trivially_copy_constructible_type, is_trivially_copy_constructible_v)                                           \
  X(is_trivially_move_constructible_type, is_trivially_move_constructible_v)                                           \
  X(is_nothrow_default_constructible_type, is_nothrow_default_constructible_v)                                         \
  X(is_nothrow_copy_constructible_type, is_nothrow_copy_constructible_v)                                               \
  X(is_nothrow_move_constructible_type, is_nothrow_move_constructible_v)

#define ASSIGNMENTS(X)                                                                                                 \
  X(is_copy_assignable_type, is_copy_assignable_v)                                                                     \
  X(is_move_assignable_type, is_move_assignable_v)                                                                     \
  X(is_trivially_copy_assignable_type, is_trivially_copy_assignable_v)                                                 \
  X(is_trivially_move_assignable_type, is_trivially_move_assignable_v)                                                 \
  X(is_nothrow_copy_assignable_type, is_nothrow_copy_assignable_v)                                                     \
  X(is_nothrow_move_assignable_type, is_nothrow_move_assignable_v)

#define TRANSFORMATIONS(X)                                                                                             \
  X(remove_const)                                                                                                      \
  X(remove_volatile)                                                                                                   \
  X(remove_cv)                                                                                                         \
  X(add_const)                                                                                                         \
  X(add_volatile)                                                                                                      \
  X(add_cv)                                                                                                            \
  X(remove_reference)                                                                                                  \
  X(add_lvalue_reference)                                                                                              \
  X(add_rvalue_reference)                                                                                              \
  X(remove_extent)                                                                                                     \
  X(remove_all_extents)                                                                                                \
  X(remove_pointer)                                                                                                    \
  X(add_pointer)                                                                                                       \
  X(remove_cvref)                                                                                                      \
  X(decay)

#define SAME_VALUE(function, trait) static_assert(function(^^T) == std::trait<T>);
#define SAME_TYPE(function) static_assert(function(^^T) == dealias(^^std::function##_t<T>));

template <typename T, bool IsComplete = true>
consteval bool test_type() {
  PREDICATES(SAME_VALUE)
  TRANSFORMATIONS(SAME_TYPE)
  if constexpr (IsComplete) {
    PREDICATES_OF_COMPLETE_TYPES(SAME_VALUE)
    ASSIGNMENTS(SAME_VALUE)
  }
  return true;
}

template <typename... Ts>
consteval bool test_types() {
  return (test_type<Ts>() && ...);
}

static_assert(test_types<void, const void, std::nullptr_t, bool, char, int, const int, volatile unsigned, const volatile long,
                         float, double, const long double>());
#ifdef __STDCPP_FLOAT16_T__
static_assert(test_types<std::float16_t, const std::float16_t>());
#endif
#ifdef __STDCPP_FLOAT32_T__
static_assert(test_types<std::float32_t>());
#endif
#ifdef __STDCPP_FLOAT64_T__
static_assert(test_types<std::float64_t>());
#endif
#ifdef __STDCPP_FLOAT128_T__
static_assert(test_types<std::float128_t>());
#endif
#ifdef __STDCPP_BFLOAT16_T__
static_assert(test_types<std::bfloat16_t>());
#endif
static_assert(test_types<int*, int* const, int* __restrict, int&, const int&, int&&, void*, Incomplete*, Incomplete&,
                         int Empty::*, int (Empty::*)(), int (Empty::*const)() const>());
static_assert(test_types<int[], int[3], int[3][4], int[][4], const int[2][3], int (&)[3], Empty[2], Private[2]>());
static_assert(test_types<void(), int(int, ...), void() const, void() const& noexcept, void (*)(), void (&)()>());
static_assert(test_types<Enum, const Enum, Empty, const Empty, Final, Polymorphic, Abstract, Derived, const Derived, Virtual, Union, Private,
                         Template<4>, const Template<5>, std::vector<info>>());
static_assert(test_type<Incomplete, false>() && test_type<const Incomplete, false>());
static_assert(test_type<Incomplete[], false>() && test_type<Incomplete[2], false>());
static_assert(test_type<IncompleteUnion, false>());

// An alias has the properties of its type.
using Alias = const Final;
static_assert(is_final_type(^^Alias) && is_const_type(^^Alias) && !is_empty_type(^^Alias));
static_assert(remove_const(^^Alias) == ^^Final);
static_assert(add_const(^^Alias) == ^^const Final);

// Operands that are no types
#define NO_TYPE(function, ...)                                                                                         \
  THROWS(function, info{});                                                                                            \
  THROWS(function, ^^::);                                                                                              \
  THROWS(function, ^^ns);                                                                                              \
  THROWS(function, ^^variable);                                                                                        \
  THROWS(function, ^^std::vector);                                                                                     \
  THROWS(function, ^^Final::i);                                                                                        \
  THROWS(function, std::meta::reflect_constant(3));                                                                    \
  THROWS(function, ^^constant);
PREDICATES(NO_TYPE)
PREDICATES_OF_COMPLETE_TYPES(NO_TYPE)
ASSIGNMENTS(NO_TYPE)
TRANSFORMATIONS(NO_TYPE)
NO_TYPE(underlying_type)
NO_TYPE(make_signed)
NO_TYPE(make_unsigned)

// Incomplete types
#define INCOMPLETE(function, ...)                                                                                      \
  THROWS(function, ^^Incomplete);                                                                                      \
  THROWS(function, ^^const Incomplete);
PREDICATES_OF_COMPLETE_TYPES(INCOMPLETE)
THROWS(is_trivially_copyable_type, ^^Incomplete[2]);
THROWS(is_default_constructible_type, ^^Incomplete[2]);
static_assert(!is_empty_type(^^IncompleteUnion));

// Two operands
#define PAIRS(X)                                                                                                       \
  X(is_same_type, is_same_v)                                                                                           \
  X(is_base_of_type, is_base_of_v)                                                                                     \
  X(is_virtual_base_of_type, is_virtual_base_of_v)                                                                     \
  X(is_convertible_type, is_convertible_v)                                                                             \
  X(is_nothrow_convertible_type, is_nothrow_convertible_v)                                                             \
  X(is_layout_compatible_type, is_layout_compatible_v)                                                                 \
  X(is_pointer_interconvertible_base_of_type, is_pointer_interconvertible_base_of_v)                                   \
  X(is_assignable_type, is_assignable_v)                                                                               \
  X(is_trivially_assignable_type, is_trivially_assignable_v)                                                           \
  X(is_nothrow_assignable_type, is_nothrow_assignable_v)                                                               \
  X(reference_constructs_from_temporary, reference_constructs_from_temporary_v)                                        \
  X(reference_converts_from_temporary, reference_converts_from_temporary_v)
#define SAME_VALUE_OF_PAIR(function, trait) static_assert(function(^^T, ^^U) == std::trait<T, U>);
#define NO_TYPE_IN_PAIR(function, trait)                                                                               \
  THROWS(function, ^^int, info{});                                                                                     \
  THROWS(function, ^^ns, ^^int);                                                                                       \
  THROWS(function, ^^int, ^^variable);

template <typename T, typename U>
consteval bool test_pair() {
  PAIRS(SAME_VALUE_OF_PAIR)
  return true;
}
static_assert(test_pair<int, int>() && test_pair<int, const int>() && test_pair<int&, int>() && test_pair<const int&, long>());
static_assert(test_pair<Empty, Derived>() && test_pair<Empty, Virtual>() && test_pair<Derived, int>());
static_assert(test_pair<void, void>() && test_pair<void(), void()>() && test_pair<int[3], int[3]>());
static_assert(test_pair<Derived&, Derived>() && test_pair<Union&, const Union&>());
PAIRS(NO_TYPE_IN_PAIR)
THROWS(is_base_of_type, ^^Empty, ^^Incomplete);
THROWS(is_layout_compatible_type, ^^Incomplete, ^^Empty);
static_assert(is_same_type(^^Incomplete, ^^Incomplete) && !is_same_type(^^Incomplete, ^^const Incomplete));

// A type and a list of types
static_assert(is_constructible_type(^^Derived, {^^int}) && !is_constructible_type(^^Derived, {}));
static_assert(!is_constructible_type(^^Derived, {^^int, ^^int}) && is_constructible_type(^^int, std::vector<info>{}));
static_assert(is_nothrow_constructible_type(^^Derived, {^^int}) && !is_nothrow_constructible_type(^^Derived, {^^Derived}));
static_assert(is_trivially_constructible_type(^^int, {^^long}) && !is_trivially_constructible_type(^^Derived, {^^int}));
TEMPLATE_THROWS(is_constructible_type, ^^int, {^^int, info{}});
TEMPLATE_THROWS(is_constructible_type, ^^variable, {^^int});
TEMPLATE_THROWS(is_trivially_constructible_type, ^^int, {^^ns});
TEMPLATE_THROWS(is_nothrow_constructible_type, ^^Incomplete, {^^int});

// Extents, enumerations and signs
static_assert(extent(^^int[3][4], 1) == 4 && extent(^^int[3][4], 2) == 0 && extent(^^int, 7) == 0);
static_assert(extent(^^int[][4]) == 0 && extent(^^int[][4], 1) == 4 && rank(^^int[][4]) == 2);
static_assert(underlying_type(^^Enum) == ^^short);
static_assert(underlying_type(^^const Enum) == ^^short);
THROWS(underlying_type, ^^int);
THROWS(underlying_type, ^^Empty);
static_assert(make_signed(^^const unsigned) == ^^const int);
static_assert(make_unsigned(^^Enum) == ^^unsigned short);
THROWS(make_signed, ^^bool);
THROWS(make_unsigned, ^^float);

// A failing call is a substitution failure.
template <typename T>
concept has_underlying_type = requires { typename [:underlying_type(^^T):]; };
static_assert(has_underlying_type<Enum> && !has_underlying_type<int>);

template <typename T, bool = is_empty_type(^^T)>
constexpr int overload(int) {
  return is_empty_type(^^T);
}
template <typename T>
constexpr int overload(...) {
  return 2;
}
static_assert(overload<Empty>(0) == 1 && overload<Final>(0) == 0 && overload<Incomplete>(0) == 2);

// The class is defined by the first question about it, and a later definition counts.
static_assert(is_aggregate_type(^^Template<6>) && size_of(^^Template<6>) == 6 * sizeof(int));
struct Incomplete {};
static_assert(is_empty_type(^^Incomplete) && is_trivially_copyable_type(^^Incomplete[2]));

int main(int, char**) { return 0; }
