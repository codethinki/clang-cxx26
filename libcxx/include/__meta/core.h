// -*- C++ -*-
//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef _LIBCPP___META_CORE_H
#define _LIBCPP___META_CORE_H

// The functions of <meta> that only ask the compiler about types. This header
// includes nothing but the configuration, so that every other header can use
// reflection. A function that fails throws a meta::exception if <meta> is
// included, else the call is not a constant expression.

#include <__config>

#if !defined(_LIBCPP_HAS_NO_PRAGMA_SYSTEM_HEADER)
#  pragma GCC system_header
#endif

#if _LIBCPP_STD_VER >= 26

_LIBCPP_BEGIN_NAMESPACE_REFLECTION_V2

// An opaque handle to a reflected entity.
using info = decltype(^^int);

namespace __detail {
enum : unsigned {

  // non-exposed metafunctions
  __metafn_get_begin_enumerator_decl_of,
  __metafn_get_get_next_enumerator_decl_of,
  __metafn_get_ith_base_of,
  __metafn_get_ith_template_argument_of,
  __metafn_get_begin_member_decl_of,
  __metafn_get_next_member_decl_of,
  __metafn_is_structural_type,
  __metafn_map_decl_to_entity,

  // CXX26 metafunctions
  __metafn_identifier_of,
  __metafn_has_identifier,
  __metafn_operator_of,
  __metafn_source_location_of,
  __metafn_type_of,
  __metafn_parent_of,
  __metafn_has_parent,
  __metafn_underlying_entity_of,
  __metafn_object_of,
  __metafn_constant_of,
  __metafn_template_of,
  __metafn_substitute,
  __metafn_extract,
  __metafn_is_public,
  __metafn_is_protected,
  __metafn_is_private,
  __metafn_is_virtual,
  __metafn_is_pure_virtual,
  __metafn_is_override,
  __metafn_is_deleted,
  __metafn_is_defaulted,
  __metafn_is_explicit,
  __metafn_is_noexcept,
  __metafn_is_bit_field,
  __metafn_is_enumerator,
  __metafn_is_final,
  __metafn_is_const,
  __metafn_is_volatile,
  __metafn_is_mutable_member,
  __metafn_is_lvalue_reference_qualified,
  __metafn_is_rvalue_reference_qualified,
  __metafn_has_static_storage_duration,
  __metafn_has_thread_storage_duration,
  __metafn_has_automatic_storage_duration,
  __metafn_has_internal_linkage,
  __metafn_has_module_linkage,
  __metafn_has_external_linkage,
  __metafn_has_linkage,
  __metafn_is_class_member,
  __metafn_is_namespace_member,
  __metafn_is_nonstatic_data_member,
  __metafn_is_static_member,
  __metafn_is_base,
  __metafn_is_data_member_spec,
  __metafn_is_namespace,
  __metafn_is_function,
  __metafn_is_variable,
  __metafn_is_type,
  __metafn_is_alias,
  __metafn_is_complete_type,
  __metafn_has_complete_definition,
  __metafn_is_enumerable_type,
  __metafn_is_template,
  __metafn_is_function_template,
  __metafn_is_variable_template,
  __metafn_is_class_template,
  __metafn_is_alias_template,
  __metafn_is_conversion_function_template,
  __metafn_is_operator_function_template,
  __metafn_is_literal_operator_template,
  __metafn_is_constructor_template,
  __metafn_is_concept,
  __metafn_is_structured_binding,
  __metafn_is_value,
  __metafn_is_object,
  __metafn_has_template_arguments,
  __metafn_has_default_member_initializer,
  __metafn_is_conversion_function,
  __metafn_is_operator_function,
  __metafn_is_literal_operator,
  __metafn_is_constructor,
  __metafn_is_default_constructor,
  __metafn_is_copy_constructor,
  __metafn_is_move_constructor,
  __metafn_is_assignment,
  __metafn_is_copy_assignment,
  __metafn_is_move_assignment,
  __metafn_is_destructor,
  __metafn_is_special_member_function,
  __metafn_is_user_provided,
  __metafn_is_user_declared,
  __metafn_reflect_result,
  __metafn_data_member_spec,
  __metafn_define_aggregate,
  __metafn_offset_of,
  __metafn_size_of,
  __metafn_bit_offset_of,
  __metafn_bit_size_of,
  __metafn_alignment_of,
  __metafn_has_c_language_linkage,

  // P3096 parameter reflection metafunctions
  __metafn_get_ith_parameter_of,
  __metafn_is_vararg_function,
  __metafn_has_default_argument,
  __metafn_is_explicit_object_parameter,
  __metafn_is_function_parameter,
  __metafn_return_type_of,
  __metafn_variable_of,

  // P3394 annotation metafunctions
  __metafn_get_ith_annotation_of,
  __metafn_is_annotation,

  // P3493 accessibility metafunctions
  __metafn_access_context,
  __metafn_current_function,
  __metafn_current_class,
  __metafn_current_namespace,
  __metafn_is_accessible,

  // Other bespoke functions (not proposed at this time)
  __metafn_is_access_specified,
  __metafn_reflect_invoke,

  // P4033 extension: completing unscoped (C-style) enums

  __metafn_is_closure_type,

  // P3491R3 string-literal helper
  __metafn_is_string_literal,
  __metafn_reflect_array_object,

  // [meta.reflection.traits]
  __metafn_is_void_type,
  __metafn_is_null_pointer_type,
  __metafn_is_integral_type,
  __metafn_is_floating_point_type,
  __metafn_is_array_type,
  __metafn_is_pointer_type,
  __metafn_is_lvalue_reference_type,
  __metafn_is_rvalue_reference_type,
  __metafn_is_member_object_pointer_type,
  __metafn_is_member_function_pointer_type,
  __metafn_is_enum_type,
  __metafn_is_union_type,
  __metafn_is_class_type,
  __metafn_is_function_type,
  __metafn_is_reference_type,
  __metafn_is_arithmetic_type,
  __metafn_is_fundamental_type,
  __metafn_is_object_type,
  __metafn_is_scalar_type,
  __metafn_is_compound_type,
  __metafn_is_member_pointer_type,
  __metafn_is_const_type,
  __metafn_is_volatile_type,
  __metafn_is_trivially_copyable_type,
  __metafn_is_standard_layout_type,
  __metafn_is_empty_type,
  __metafn_is_polymorphic_type,
  __metafn_is_abstract_type,
  __metafn_is_final_type,
  __metafn_is_aggregate_type,
  __metafn_is_implicit_lifetime_type,
  __metafn_is_signed_type,
  __metafn_is_unsigned_type,
  __metafn_is_bounded_array_type,
  __metafn_is_unbounded_array_type,
  __metafn_is_scoped_enum_type,
  __metafn_is_destructible_type,
  __metafn_is_trivially_destructible_type,
  __metafn_is_nothrow_destructible_type,
  __metafn_has_virtual_destructor,
  __metafn_has_unique_object_representations,
  __metafn_is_default_constructible_type,
  __metafn_is_copy_constructible_type,
  __metafn_is_move_constructible_type,
  __metafn_is_copy_assignable_type,
  __metafn_is_move_assignable_type,
  __metafn_is_trivially_default_constructible_type,
  __metafn_is_trivially_copy_constructible_type,
  __metafn_is_trivially_move_constructible_type,
  __metafn_is_trivially_copy_assignable_type,
  __metafn_is_trivially_move_assignable_type,
  __metafn_is_nothrow_default_constructible_type,
  __metafn_is_nothrow_copy_constructible_type,
  __metafn_is_nothrow_move_constructible_type,
  __metafn_is_nothrow_copy_assignable_type,
  __metafn_is_nothrow_move_assignable_type,
  __metafn_rank,
  __metafn_extent,
  __metafn_is_assignable_type,
  __metafn_is_trivially_assignable_type,
  __metafn_is_nothrow_assignable_type,
  __metafn_reference_constructs_from_temporary,
  __metafn_reference_converts_from_temporary,
  __metafn_is_same_type,
  __metafn_is_base_of_type,
  __metafn_is_virtual_base_of_type,
  __metafn_is_convertible_type,
  __metafn_is_nothrow_convertible_type,
  __metafn_is_layout_compatible_type,
  __metafn_is_pointer_interconvertible_base_of_type,
  __metafn_is_constructible_type,
  __metafn_is_trivially_constructible_type,
  __metafn_is_nothrow_constructible_type,
  __metafn_add_const,
  __metafn_add_volatile,
  __metafn_add_cv,
  __metafn_remove_const,
  __metafn_remove_volatile,
  __metafn_remove_cv,
  __metafn_remove_reference,
  __metafn_add_lvalue_reference,
  __metafn_add_rvalue_reference,
  __metafn_make_signed,
  __metafn_make_unsigned,
  __metafn_remove_extent,
  __metafn_remove_all_extents,
  __metafn_remove_pointer,
  __metafn_add_pointer,
  __metafn_remove_cvref,
  __metafn_decay,
  __metafn_underlying_type,
};

consteval auto __underlying_entity_of(info __r) -> info {
  return __metafunction(__detail::__metafn_underlying_entity_of, __r, ^^__underlying_entity_of);
}

} // namespace __detail

// Returns a reflection of the canonical type for the reflected type.
consteval auto dealias(info __r) -> info {
  return __metafunction(__detail::__metafn_underlying_entity_of, __r, ^^dealias);
}

consteval auto is_class_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_class_type, __r, ^^is_class_type);
}

consteval auto __is_closure_type(info __r) -> bool { return __metafunction(__detail::__metafn_is_closure_type, __r); }

// Returns true if the reflected entity is a complete type.
consteval auto is_complete_type(info __r) -> bool { return __metafunction(__detail::__metafn_is_complete_type, __r); }

// Returns true if the reflected entity is an enumerable type.
consteval auto is_enumerable_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_enumerable_type, __r);
}

// Returns whether the reflected entity is a type.
consteval auto is_type(info __r) -> bool { return __metafunction(__detail::__metafn_is_type, __r); }

consteval auto is_void_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_void_type, __r, ^^is_void_type);
}

consteval auto is_null_pointer_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_null_pointer_type, __r, ^^is_null_pointer_type);
}

consteval auto is_integral_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_integral_type, __r, ^^is_integral_type);
}

consteval auto is_floating_point_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_floating_point_type, __r, ^^is_floating_point_type);
}

consteval auto is_array_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_array_type, __r, ^^is_array_type);
}

consteval auto is_pointer_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_pointer_type, __r, ^^is_pointer_type);
}

consteval auto is_lvalue_reference_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_lvalue_reference_type, __r, ^^is_lvalue_reference_type);
}

consteval auto is_rvalue_reference_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_rvalue_reference_type, __r, ^^is_rvalue_reference_type);
}

consteval auto is_member_object_pointer_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_member_object_pointer_type, __r, ^^is_member_object_pointer_type);
}

consteval auto is_member_function_pointer_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_member_function_pointer_type, __r, ^^is_member_function_pointer_type);
}

consteval auto is_enum_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_enum_type, __r, ^^is_enum_type);
}

consteval auto is_union_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_union_type, __r, ^^is_union_type);
}

consteval auto is_function_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_function_type, __r, ^^is_function_type);
}

consteval auto is_reference_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_reference_type, __r, ^^is_reference_type);
}

consteval auto is_arithmetic_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_arithmetic_type, __r, ^^is_arithmetic_type);
}

consteval auto is_fundamental_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_fundamental_type, __r, ^^is_fundamental_type);
}

consteval auto is_object_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_object_type, __r, ^^is_object_type);
}

consteval auto is_scalar_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_scalar_type, __r, ^^is_scalar_type);
}

consteval auto is_compound_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_compound_type, __r, ^^is_compound_type);
}

consteval auto is_member_pointer_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_member_pointer_type, __r, ^^is_member_pointer_type);
}

consteval auto is_const_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_const_type, __r, ^^is_const_type);
}

consteval auto is_volatile_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_volatile_type, __r, ^^is_volatile_type);
}

consteval auto is_trivially_copyable_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_trivially_copyable_type, __r, ^^is_trivially_copyable_type);
}

consteval auto is_standard_layout_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_standard_layout_type, __r, ^^is_standard_layout_type);
}

consteval auto is_empty_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_empty_type, __r, ^^is_empty_type);
}

consteval auto is_polymorphic_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_polymorphic_type, __r, ^^is_polymorphic_type);
}

consteval auto is_abstract_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_abstract_type, __r, ^^is_abstract_type);
}

consteval auto is_final_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_final_type, __r, ^^is_final_type);
}

consteval auto is_aggregate_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_aggregate_type, __r, ^^is_aggregate_type);
}

consteval auto is_signed_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_signed_type, __r, ^^is_signed_type);
}

consteval auto is_unsigned_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_unsigned_type, __r, ^^is_unsigned_type);
}

consteval auto is_bounded_array_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_bounded_array_type, __r, ^^is_bounded_array_type);
}

consteval auto is_unbounded_array_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_unbounded_array_type, __r, ^^is_unbounded_array_type);
}

consteval auto is_scoped_enum_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_scoped_enum_type, __r, ^^is_scoped_enum_type);
}

consteval auto is_default_constructible_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_default_constructible_type, __r, ^^is_default_constructible_type);
}

consteval auto is_copy_constructible_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_copy_constructible_type, __r, ^^is_copy_constructible_type);
}

consteval auto is_move_constructible_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_move_constructible_type, __r, ^^is_move_constructible_type);
}

consteval auto is_assignable_type(info __dst, info __src) -> bool {
  return __metafunction(__detail::__metafn_is_assignable_type, __dst, __src, ^^is_assignable_type);
}

consteval auto is_copy_assignable_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_copy_assignable_type, __r, ^^is_copy_assignable_type);
}

consteval auto is_move_assignable_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_move_assignable_type, __r, ^^is_move_assignable_type);
}

consteval auto is_destructible_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_destructible_type, __r, ^^is_destructible_type);
}

consteval auto is_trivially_default_constructible_type(info __r) -> bool {
  return __metafunction(
      __detail::__metafn_is_trivially_default_constructible_type, __r, ^^is_trivially_default_constructible_type);
}

consteval auto is_trivially_copy_constructible_type(info __r) -> bool {
  return __metafunction(
      __detail::__metafn_is_trivially_copy_constructible_type, __r, ^^is_trivially_copy_constructible_type);
}

consteval auto is_trivially_move_constructible_type(info __r) -> bool {
  return __metafunction(
      __detail::__metafn_is_trivially_move_constructible_type, __r, ^^is_trivially_move_constructible_type);
}

consteval auto is_trivially_assignable_type(info __dst, info __src) -> bool {
  return __metafunction(__detail::__metafn_is_trivially_assignable_type, __dst, __src, ^^is_trivially_assignable_type);
}

consteval auto is_trivially_copy_assignable_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_trivially_copy_assignable_type, __r, ^^is_trivially_copy_assignable_type);
}

consteval auto is_trivially_move_assignable_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_trivially_move_assignable_type, __r, ^^is_trivially_move_assignable_type);
}

consteval auto is_trivially_destructible_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_trivially_destructible_type, __r, ^^is_trivially_destructible_type);
}

consteval auto is_nothrow_default_constructible_type(info __r) -> bool {
  return __metafunction(
      __detail::__metafn_is_nothrow_default_constructible_type, __r, ^^is_nothrow_default_constructible_type);
}

consteval auto is_nothrow_copy_constructible_type(info __r) -> bool {
  return __metafunction(
      __detail::__metafn_is_nothrow_copy_constructible_type, __r, ^^is_nothrow_copy_constructible_type);
}

consteval auto is_nothrow_move_constructible_type(info __r) -> bool {
  return __metafunction(
      __detail::__metafn_is_nothrow_move_constructible_type, __r, ^^is_nothrow_move_constructible_type);
}

consteval auto is_nothrow_assignable_type(info __dst, info __src) -> bool {
  return __metafunction(__detail::__metafn_is_nothrow_assignable_type, __dst, __src, ^^is_nothrow_assignable_type);
}

consteval auto is_nothrow_copy_assignable_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_nothrow_copy_assignable_type, __r, ^^is_nothrow_copy_assignable_type);
}

consteval auto is_nothrow_move_assignable_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_nothrow_move_assignable_type, __r, ^^is_nothrow_move_assignable_type);
}

consteval auto is_nothrow_destructible_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_nothrow_destructible_type, __r, ^^is_nothrow_destructible_type);
}

consteval auto is_implicit_lifetime_type(info __r) -> bool {
  return __metafunction(__detail::__metafn_is_implicit_lifetime_type, __r, ^^is_implicit_lifetime_type);
}

consteval auto is_virtual_base_of_type(info __base, info __derived) -> bool {
  return __metafunction(__detail::__metafn_is_virtual_base_of_type, __base, __derived, ^^is_virtual_base_of_type);
}

consteval auto is_layout_compatible_type(info __type1, info __type2) -> bool {
  return __metafunction(__detail::__metafn_is_layout_compatible_type, __type1, __type2, ^^is_layout_compatible_type);
}

consteval auto is_pointer_interconvertible_base_of_type(info __base, info __derived) -> bool {
  return __metafunction(
      __detail::__metafn_is_pointer_interconvertible_base_of_type,
      __base,
      __derived,
      ^^is_pointer_interconvertible_base_of_type);
}

consteval auto has_virtual_destructor(info __r) -> bool {
  return __metafunction(__detail::__metafn_has_virtual_destructor, __r, ^^has_virtual_destructor);
}

consteval auto has_unique_object_representations(info __r) -> bool {
  return __metafunction(__detail::__metafn_has_unique_object_representations, __r, ^^has_unique_object_representations);
}

consteval auto reference_constructs_from_temporary(info __dst, info __src) -> bool {
  return __metafunction(
      __detail::__metafn_reference_constructs_from_temporary, __dst, __src, ^^reference_constructs_from_temporary);
}

consteval auto reference_converts_from_temporary(info __dst, info __src) -> bool {
  return __metafunction(
      __detail::__metafn_reference_converts_from_temporary, __dst, __src, ^^reference_converts_from_temporary);
}

consteval auto rank(info __r) -> decltype(sizeof(0)) { return __metafunction(__detail::__metafn_rank, __r, ^^rank); }

consteval auto extent(info __r, unsigned __i = 0) -> decltype(sizeof(0)) {
  return __metafunction(__detail::__metafn_extent, __r, __i, ^^extent);
}

consteval auto is_same_type(info __r, info __s) -> bool {
  return __metafunction(__detail::__metafn_is_same_type, __r, __s, ^^is_same_type);
}

consteval auto is_base_of_type(info __r, info __s) -> bool {
  return __metafunction(__detail::__metafn_is_base_of_type, __r, __s, ^^is_base_of_type);
}

consteval auto is_convertible_type(info __r, info __s) -> bool {
  return __metafunction(__detail::__metafn_is_convertible_type, __r, __s, ^^is_convertible_type);
}

consteval auto is_nothrow_convertible_type(info __r, info __s) -> bool {
  return __metafunction(__detail::__metafn_is_nothrow_convertible_type, __r, __s, ^^is_nothrow_convertible_type);
}

consteval auto remove_const(info __type) -> info {
  return __metafunction(__detail::__metafn_remove_const, __type, ^^remove_const);
}

consteval auto remove_volatile(info __type) -> info {
  return __metafunction(__detail::__metafn_remove_volatile, __type, ^^remove_volatile);
}

consteval auto remove_cv(info __type) -> info {
  return __metafunction(__detail::__metafn_remove_cv, __type, ^^remove_cv);
}

consteval auto add_const(info __type) -> info {
  return __metafunction(__detail::__metafn_add_const, __type, ^^add_const);
}

consteval auto add_volatile(info __type) -> info {
  return __metafunction(__detail::__metafn_add_volatile, __type, ^^add_volatile);
}

consteval auto add_cv(info __type) -> info { return __metafunction(__detail::__metafn_add_cv, __type, ^^add_cv); }

consteval auto remove_reference(info __type) -> info {
  return __metafunction(__detail::__metafn_remove_reference, __type, ^^remove_reference);
}

consteval auto add_lvalue_reference(info __type) -> info {
  return __metafunction(__detail::__metafn_add_lvalue_reference, __type, ^^add_lvalue_reference);
}

consteval auto add_rvalue_reference(info __type) -> info {
  return __metafunction(__detail::__metafn_add_rvalue_reference, __type, ^^add_rvalue_reference);
}

consteval auto remove_extent(info __type) -> info {
  return __metafunction(__detail::__metafn_remove_extent, __type, ^^remove_extent);
}

consteval auto remove_all_extents(info __type) -> info {
  return __metafunction(__detail::__metafn_remove_all_extents, __type, ^^remove_all_extents);
}

consteval auto remove_pointer(info __type) -> info {
  return __metafunction(__detail::__metafn_remove_pointer, __type, ^^remove_pointer);
}

consteval auto add_pointer(info __type) -> info {
  return __metafunction(__detail::__metafn_add_pointer, __type, ^^add_pointer);
}

consteval auto remove_cvref(info __type) -> info {
  return __metafunction(__detail::__metafn_remove_cvref, __type, ^^remove_cvref);
}

consteval auto decay(info __type) -> info { return __metafunction(__detail::__metafn_decay, __type, ^^decay); }

consteval auto underlying_type(info __type) -> info {
  return __metafunction(__detail::__metafn_underlying_type, __type, ^^underlying_type);
}

_LIBCPP_END_NAMESPACE_REFLECTION_V2

#endif // _LIBCPP_STD_VER >= 26

#endif // _LIBCPP___META_CORE_H
