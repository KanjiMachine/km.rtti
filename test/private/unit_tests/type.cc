//!
//! @file   unit_tests/type.cc
//! @author KanjiMachine
//! @brief  Unit tests for km::rtti::type.
//!

// km.common
#include <km/span.h>
#include <km/span_utils.h>
#include <km/traits.h>

// km.test
#include <km/test/framework.h>

// km.rtti
#include <km/rtti/default_data.h>
#include <km/rtti/extension_framework.h>
#include <km/rtti/formal_argument.h>
#include <km/rtti/object.h>
#include <km/rtti/system.h>
#include <km/rtti/type.h>

#include "utils.h"

namespace km::rtti::test
{

// Test the is_valid() and invalid() methods of type.
KM_TEST("km/rtti/type/invalid")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	type const invalid_type_1;
	type const invalid_type_2 = type::invalid();
	KM_TEST_REQUIRED(!invalid_type_1.is_valid());
	KM_TEST_REQUIRED(!invalid_type_2.is_valid());
	KM_TEST_REQUIRED(invalid_type_1 == invalid_type_2);
}

// Test that the type object returned by query_type() is valid.
// Also check that the type is in the global registry.
KM_TEST("km/rtti/type/query_type")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	type const type_void = query_type<void>();
	KM_TEST_REQUIRED(type_void.is_valid());
	KM_TEST_REQUIRED(type_void != type::invalid());

	// The type must be in the global registry.
	KM_TEST_REQUIRED(is_in_container(global_registry::get_types(), type_void));
}

// Test that multiple calls to query_type() with the same type return equivalent type objects.
KM_TEST("km/rtti/type/query_same")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	type const type_int_1 = query_type<int>();
	type const type_int_2 = query_type<int>();
	KM_TEST_REQUIRED(type_int_1.is_valid());
	KM_TEST_REQUIRED(type_int_2.is_valid());
	KM_TEST_REQUIRED(type_int_1 == type_int_2);
}

//! @brief Enum type for RTTI unit tests.
enum class simple_enum : uint16_t {};

//! @brief Class/struct type for RTTI unit tests.
struct simple_struct_type {};

// Test that multiple calls to query_type() with different types return different type objects.
KM_TEST("km/rtti/type/query_different")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	type const type_void = query_type<void>();
	type const type_char = query_type<char>();
	type const type_char_pointer = query_type<char*>();
	type const type_float = query_type<float>();
	type const type_simple_enum = query_type<simple_enum>();
	type const type_simple_struct_type = query_type<simple_struct_type>();

	KM_TEST_REQUIRED(type_void.is_valid());
	KM_TEST_REQUIRED(type_char.is_valid());
	KM_TEST_REQUIRED(type_char_pointer.is_valid());
	KM_TEST_REQUIRED(type_float.is_valid());
	KM_TEST_REQUIRED(type_simple_enum.is_valid());
	KM_TEST_REQUIRED(type_simple_struct_type.is_valid());

	KM_TEST_REQUIRED(type_void != type_char);
	KM_TEST_REQUIRED(type_void != type_char_pointer);
	KM_TEST_REQUIRED(type_void != type_float);
	KM_TEST_REQUIRED(type_void != type_simple_enum);
	KM_TEST_REQUIRED(type_void != type_simple_struct_type);

	KM_TEST_REQUIRED(type_char != type_char_pointer);
	KM_TEST_REQUIRED(type_char != type_float);
	KM_TEST_REQUIRED(type_char != type_simple_enum);
	KM_TEST_REQUIRED(type_char != type_simple_struct_type);

	KM_TEST_REQUIRED(type_char_pointer != type_float);
	KM_TEST_REQUIRED(type_char_pointer != type_simple_enum);
	KM_TEST_REQUIRED(type_char_pointer != type_simple_struct_type);

	KM_TEST_REQUIRED(type_float != type_simple_enum);
	KM_TEST_REQUIRED(type_float != type_simple_struct_type);

	KM_TEST_REQUIRED(type_simple_enum != type_simple_struct_type);
}

// Test that cvr qualifiers are dropped when using query_type().
KM_TEST("km/rtti/type/query_type_drops_cvr")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	type const type_int = query_type<int>();
	type const type_int_const = query_type<int const>();
	type const type_int_volatile = query_type<int volatile>();
	type const type_int_const_volatile = query_type<int const volatile>();

	type const type_int_lvalue_reference = query_type<int&>();
	type const type_int_const_lvalue_reference = query_type<int const&>();
	type const type_int_volatile_lvalue_reference = query_type<int volatile&>();
	type const type_int_const_volatile_lvalue_reference = query_type<int const volatile&>();

	type const type_int_rvalue_reference = query_type<int&&>();
	type const type_int_const_rvalue_reference = query_type<int const&&>();
	type const type_int_volatile_rvalue_reference = query_type<int volatile&&>();
	type const type_int_const_volatile_rvalue_reference = query_type<int const volatile&&>();

	type const type_int_pointer = query_type<int*>();
	type const type_int_const_pointer = query_type<int const*>();
	type const type_int_volatile_pointer = query_type<int volatile*>();
	type const type_int_const_volatile_pointer = query_type<int const volatile*>();

	type const type_int_array_4 = query_type<int[4]>();
	type const type_int_const_array_4 = query_type<int const [4]>();
	type const type_int_volatile_array_4 = query_type<int volatile[4]>();
	type const type_int_const_volatile_array_4 = query_type<int const volatile[4]>();

	type const type_int_array_3 = query_type<int[3]>();

	type const type_int_array_unbound = query_type<int[]>();
	type const type_int_const_array_unbound = query_type<int const []>();
	type const type_int_volatile_array_unbound = query_type<int volatile[]>();
	type const type_int_const_volatile_array_unbound = query_type<int const volatile[]>();

	KM_TEST_REQUIRED(type_int.is_valid());
	KM_TEST_REQUIRED(type_int_const.is_valid());
	KM_TEST_REQUIRED(type_int_volatile.is_valid());
	KM_TEST_REQUIRED(type_int_const_volatile.is_valid());

	KM_TEST_REQUIRED(type_int_lvalue_reference.is_valid());
	KM_TEST_REQUIRED(type_int_const_lvalue_reference.is_valid());
	KM_TEST_REQUIRED(type_int_volatile_lvalue_reference.is_valid());
	KM_TEST_REQUIRED(type_int_const_volatile_lvalue_reference.is_valid());

	KM_TEST_REQUIRED(type_int_rvalue_reference.is_valid());
	KM_TEST_REQUIRED(type_int_const_rvalue_reference.is_valid());
	KM_TEST_REQUIRED(type_int_volatile_rvalue_reference.is_valid());
	KM_TEST_REQUIRED(type_int_const_volatile_rvalue_reference.is_valid());

	KM_TEST_REQUIRED(type_int_pointer.is_valid());
	KM_TEST_REQUIRED(type_int_const_pointer.is_valid());
	KM_TEST_REQUIRED(type_int_volatile_pointer.is_valid());
	KM_TEST_REQUIRED(type_int_const_volatile_pointer.is_valid());

	KM_TEST_REQUIRED(type_int_array_4.is_valid());
	KM_TEST_REQUIRED(type_int_const_array_4.is_valid());
	KM_TEST_REQUIRED(type_int_volatile_array_4.is_valid());
	KM_TEST_REQUIRED(type_int_const_volatile_array_4.is_valid());

	KM_TEST_REQUIRED(type_int_array_3.is_valid());

	KM_TEST_REQUIRED(type_int_array_unbound.is_valid());
	KM_TEST_REQUIRED(type_int_const_array_unbound.is_valid());
	KM_TEST_REQUIRED(type_int_volatile_array_unbound.is_valid());
	KM_TEST_REQUIRED(type_int_const_volatile_array_unbound.is_valid());

	KM_TEST_REQUIRED(type_int == type_int_const);
	KM_TEST_REQUIRED(type_int == type_int_volatile);
	KM_TEST_REQUIRED(type_int == type_int_const_volatile);
	KM_TEST_REQUIRED(type_int == type_int_lvalue_reference);
	KM_TEST_REQUIRED(type_int == type_int_const_lvalue_reference);
	KM_TEST_REQUIRED(type_int == type_int_volatile_lvalue_reference);
	KM_TEST_REQUIRED(type_int == type_int_const_volatile_lvalue_reference);
	KM_TEST_REQUIRED(type_int == type_int_rvalue_reference);
	KM_TEST_REQUIRED(type_int == type_int_const_rvalue_reference);
	KM_TEST_REQUIRED(type_int == type_int_volatile_rvalue_reference);
	KM_TEST_REQUIRED(type_int == type_int_const_volatile_rvalue_reference);
	KM_TEST_REQUIRED(type_int != type_int_pointer);
	KM_TEST_REQUIRED(type_int != type_int_const_pointer);
	KM_TEST_REQUIRED(type_int != type_int_volatile_pointer);
	KM_TEST_REQUIRED(type_int != type_int_const_volatile_pointer);

	KM_TEST_REQUIRED(type_int_pointer != type_int_array_unbound);
	KM_TEST_REQUIRED(type_int_pointer != type_int_array_4);
	KM_TEST_REQUIRED(type_int_pointer != type_int_const_pointer);
	KM_TEST_REQUIRED(type_int_pointer != type_int_volatile_pointer);
	KM_TEST_REQUIRED(type_int_pointer != type_int_const_volatile_pointer);

	KM_TEST_REQUIRED(type_int_const_pointer != type_int_const_array_unbound);
	KM_TEST_REQUIRED(type_int_const_pointer != type_int_const_array_4);
	KM_TEST_REQUIRED(type_int_const_pointer != type_int_volatile_pointer);
	KM_TEST_REQUIRED(type_int_const_pointer != type_int_const_volatile_pointer);

	KM_TEST_REQUIRED(type_int_volatile_pointer != type_int_volatile_array_unbound);
	KM_TEST_REQUIRED(type_int_volatile_pointer != type_int_volatile_array_4);
	KM_TEST_REQUIRED(type_int_volatile_pointer != type_int_const_volatile_pointer);

	KM_TEST_REQUIRED(type_int_const_volatile_pointer != type_int_const_volatile_array_unbound);
	KM_TEST_REQUIRED(type_int_const_volatile_pointer != type_int_const_volatile_array_4);

	KM_TEST_REQUIRED(type_int_array_4 == type_int_const_array_4);
	KM_TEST_REQUIRED(type_int_array_4 == type_int_volatile_array_4);
	KM_TEST_REQUIRED(type_int_array_4 == type_int_const_volatile_array_4);
	KM_TEST_REQUIRED(type_int_array_4 != type_int_array_3);

	KM_TEST_REQUIRED(type_int_array_unbound == type_int_const_array_unbound);
	KM_TEST_REQUIRED(type_int_array_unbound == type_int_volatile_array_unbound);
	KM_TEST_REQUIRED(type_int_array_unbound == type_int_const_volatile_array_unbound);
}

//! @brief Union type for RTTI unit tests.
union simple_union
{
	int int_field;
	float float_field;
};

// Test that the info provided by query_type<void>() is correct.
KM_TEST("km/rtti/type/cpp_types_properties/void")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	type const test_type = query_type<void>();

	KM_TEST_REQUIRED(test_type.is_valid());
	KM_TEST_REQUIRED(test_type.is_void());
	KM_TEST_REQUIRED(!test_type.is_arithmetic());
	KM_TEST_REQUIRED(!test_type.is_pointer());
	KM_TEST_REQUIRED(!test_type.is_object_pointer());
	KM_TEST_REQUIRED(!test_type.is_function_pointer());
	KM_TEST_REQUIRED(!test_type.is_enum());
	KM_TEST_REQUIRED(!test_type.is_class());
	KM_TEST_REQUIRED(!test_type.is_union());
	KM_TEST_REQUIRED(!test_type.is_function());
	KM_TEST_REQUIRED(!test_type.is_array());
	KM_TEST_REQUIRED(!test_type.is_bounded_array());
	KM_TEST_REQUIRED(!test_type.is_unbounded_array());
	KM_TEST_REQUIRED(!test_type.is_member_pointer());
	KM_TEST_REQUIRED(!test_type.is_member_object_pointer());
	KM_TEST_REQUIRED(!test_type.is_member_function_pointer());
	KM_TEST_REQUIRED(!test_type.is_object());
	KM_TEST_REQUIRED(!test_type.is_aligned());
	KM_TEST_REQUIRED(!test_type.is_default_constructible());
	KM_TEST_REQUIRED(!test_type.is_copy_constructible());
	KM_TEST_REQUIRED(!test_type.is_move_constructible());
	KM_TEST_REQUIRED(!test_type.is_destructible());
	KM_TEST_REQUIRED(!test_type.is_copy_assignable());
	KM_TEST_REQUIRED(!test_type.is_move_assignable());
	KM_TEST_REQUIRED(test_type.get_size() == 0);
	KM_TEST_REQUIRED(test_type.get_alignment() == 0);
	KM_TEST_REQUIRED(!test_type.get_pointee_type().is_valid());
	KM_TEST_REQUIRED(!test_type.can_be_dereferenced());
	KM_TEST_REQUIRED(!test_type.get_underlying_type().is_valid());
	KM_TEST_REQUIRED(!test_type.get_return_type().is_valid());
	KM_TEST_REQUIRED(test_type.get_argument_types().is_empty());
	KM_TEST_REQUIRED(!test_type.get_element_type().is_valid());
	KM_TEST_REQUIRED(test_type.get_extent() == 0);
	KM_TEST_REQUIRED(test_type.get_rank() == 0);
	KM_TEST_REQUIRED(!test_type.can_access_elements());
}

// Test that the info provided by query_type<T>() for arithmetic types is correct.
KM_TYPED_TEST(km_rtti_type_cpp_types_properties_arithmetic, "km/rtti/type/cpp_types_properties/arithmetic", Type)
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	type const test_type = query_type<Type>();

	KM_TEST_REQUIRED(test_type.is_valid());
	KM_TEST_REQUIRED(!test_type.is_void());
	KM_TEST_REQUIRED(test_type.is_arithmetic());
	KM_TEST_REQUIRED(!test_type.is_pointer());
	KM_TEST_REQUIRED(!test_type.is_object_pointer());
	KM_TEST_REQUIRED(!test_type.is_function_pointer());
	KM_TEST_REQUIRED(!test_type.is_enum());
	KM_TEST_REQUIRED(!test_type.is_class());
	KM_TEST_REQUIRED(!test_type.is_union());
	KM_TEST_REQUIRED(!test_type.is_function());
	KM_TEST_REQUIRED(!test_type.is_array());
	KM_TEST_REQUIRED(!test_type.is_bounded_array());
	KM_TEST_REQUIRED(!test_type.is_unbounded_array());
	KM_TEST_REQUIRED(!test_type.is_member_pointer());
	KM_TEST_REQUIRED(!test_type.is_member_object_pointer());
	KM_TEST_REQUIRED(!test_type.is_member_function_pointer());
	KM_TEST_REQUIRED(test_type.is_object());
	KM_TEST_REQUIRED(test_type.is_aligned());
	KM_TEST_REQUIRED(test_type.is_default_constructible());
	KM_TEST_REQUIRED(test_type.is_copy_constructible());
	KM_TEST_REQUIRED(test_type.is_move_constructible());
	KM_TEST_REQUIRED(test_type.is_destructible());
	KM_TEST_REQUIRED(test_type.is_copy_assignable());
	KM_TEST_REQUIRED(test_type.is_move_assignable());
	KM_TEST_REQUIRED(test_type.get_size() == sizeof(Type));
	KM_TEST_REQUIRED(test_type.get_alignment() == alignof(Type));
	KM_TEST_REQUIRED(!test_type.get_pointee_type().is_valid());
	KM_TEST_REQUIRED(!test_type.can_be_dereferenced());
	KM_TEST_REQUIRED(!test_type.get_underlying_type().is_valid());
	KM_TEST_REQUIRED(!test_type.get_return_type().is_valid());
	KM_TEST_REQUIRED(test_type.get_argument_types().is_empty());
	KM_TEST_REQUIRED(!test_type.get_element_type().is_valid());
	KM_TEST_REQUIRED(test_type.get_extent() == 0);
	KM_TEST_REQUIRED(test_type.get_rank() == 0);
	KM_TEST_REQUIRED(!test_type.can_access_elements());
}
KM_TYPED_TEST_INSTANCE(km_rtti_type_cpp_types_properties_arithmetic, char)
KM_TYPED_TEST_INSTANCE(km_rtti_type_cpp_types_properties_arithmetic, signed int)
KM_TYPED_TEST_INSTANCE(km_rtti_type_cpp_types_properties_arithmetic, signed short int)
KM_TYPED_TEST_INSTANCE(km_rtti_type_cpp_types_properties_arithmetic, signed long int)
KM_TYPED_TEST_INSTANCE(km_rtti_type_cpp_types_properties_arithmetic, signed long long int)
KM_TYPED_TEST_INSTANCE(km_rtti_type_cpp_types_properties_arithmetic, signed char)
KM_TYPED_TEST_INSTANCE(km_rtti_type_cpp_types_properties_arithmetic, unsigned int)
KM_TYPED_TEST_INSTANCE(km_rtti_type_cpp_types_properties_arithmetic, unsigned short int)
KM_TYPED_TEST_INSTANCE(km_rtti_type_cpp_types_properties_arithmetic, unsigned long int)
KM_TYPED_TEST_INSTANCE(km_rtti_type_cpp_types_properties_arithmetic, unsigned long long int)
KM_TYPED_TEST_INSTANCE(km_rtti_type_cpp_types_properties_arithmetic, unsigned char)
KM_TYPED_TEST_INSTANCE(km_rtti_type_cpp_types_properties_arithmetic, float)
KM_TYPED_TEST_INSTANCE(km_rtti_type_cpp_types_properties_arithmetic, double)
KM_TYPED_TEST_INSTANCE(km_rtti_type_cpp_types_properties_arithmetic, long double)

// Test that the info provided by query_type<T>() for class and union types is correct.
KM_TYPED_TEST(km_rtti_type_cpp_types_properties_class_union, "km/rtti/type/cpp_types_properties/class_union", Type)
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	type const test_type = query_type<Type>();

	KM_TEST_REQUIRED(test_type.is_valid());
	KM_TEST_REQUIRED(!test_type.is_void());
	KM_TEST_REQUIRED(!test_type.is_arithmetic());
	KM_TEST_REQUIRED(!test_type.is_pointer());
	KM_TEST_REQUIRED(!test_type.is_object_pointer());
	KM_TEST_REQUIRED(!test_type.is_function_pointer());
	KM_TEST_REQUIRED(!test_type.is_enum());
	KM_TEST_REQUIRED(test_type.is_class() == std::is_class_v<Type>);
	KM_TEST_REQUIRED(test_type.is_union() == std::is_union_v<Type>);
	KM_TEST_REQUIRED(!test_type.is_function());
	KM_TEST_REQUIRED(!test_type.is_array());
	KM_TEST_REQUIRED(!test_type.is_bounded_array());
	KM_TEST_REQUIRED(!test_type.is_unbounded_array());
	KM_TEST_REQUIRED(!test_type.is_member_pointer());
	KM_TEST_REQUIRED(!test_type.is_member_object_pointer());
	KM_TEST_REQUIRED(!test_type.is_member_function_pointer());
	KM_TEST_REQUIRED(test_type.is_object());
	// Some compilers allow defining "packed" types. This test won't work with them.
	KM_TEST_REQUIRED(test_type.is_aligned());
	KM_TEST_REQUIRED(test_type.is_default_constructible() == std::is_default_constructible_v<Type>);
	KM_TEST_REQUIRED(test_type.is_copy_constructible() == std::is_copy_constructible_v<Type>);
	KM_TEST_REQUIRED(test_type.is_move_constructible() == std::is_move_constructible_v<Type>);
	// Abstract types are not destructible in RTTI.
	KM_TEST_REQUIRED(test_type.is_destructible() == (std::is_destructible_v<Type> && !std::is_abstract_v<Type>));
	KM_TEST_REQUIRED(test_type.is_copy_assignable() == std::is_copy_assignable_v<Type>);
	KM_TEST_REQUIRED(test_type.is_move_assignable() == std::is_move_assignable_v<Type>);
	KM_TEST_REQUIRED(test_type.get_size() == sizeof(Type));
	KM_TEST_REQUIRED(test_type.get_alignment() == alignof(Type));
	KM_TEST_REQUIRED(!test_type.get_pointee_type().is_valid());
	KM_TEST_REQUIRED(!test_type.can_be_dereferenced());
	KM_TEST_REQUIRED(!test_type.get_underlying_type().is_valid());
	KM_TEST_REQUIRED(!test_type.get_return_type().is_valid());
	KM_TEST_REQUIRED(test_type.get_argument_types().is_empty());
	KM_TEST_REQUIRED(!test_type.get_element_type().is_valid());
	KM_TEST_REQUIRED(test_type.get_extent() == 0);
	KM_TEST_REQUIRED(test_type.get_rank() == 0);
	KM_TEST_REQUIRED(!test_type.can_access_elements());
}
KM_TYPED_TEST_INSTANCE(km_rtti_type_cpp_types_properties_class_union, simple_struct_type)
KM_TYPED_TEST_INSTANCE(km_rtti_type_cpp_types_properties_class_union, simple_union)

// Test that the info provided by query_type<T>() for pointer types is correct.
KM_TYPED_TEST(km_rtti_type_cpp_types_properties_pointer, "km/rtti/type/cpp_types_properties/pointer", Type)
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	type const test_type = query_type<Type>();

	KM_TEST_REQUIRED(test_type.is_valid());
	KM_TEST_REQUIRED(!test_type.is_void());
	KM_TEST_REQUIRED(!test_type.is_arithmetic());
	KM_TEST_REQUIRED(test_type.is_pointer());
	KM_TEST_REQUIRED(test_type.is_object_pointer() == traits::is_object_pointer_v<Type>);
	KM_TEST_REQUIRED(test_type.is_function_pointer() == traits::is_function_pointer_v<Type>);
	KM_TEST_REQUIRED(!test_type.is_enum());
	KM_TEST_REQUIRED(!test_type.is_class());
	KM_TEST_REQUIRED(!test_type.is_union());
	KM_TEST_REQUIRED(!test_type.is_function());
	KM_TEST_REQUIRED(!test_type.is_array());
	KM_TEST_REQUIRED(!test_type.is_bounded_array());
	KM_TEST_REQUIRED(!test_type.is_unbounded_array());
	KM_TEST_REQUIRED(!test_type.is_member_pointer());
	KM_TEST_REQUIRED(!test_type.is_member_object_pointer());
	KM_TEST_REQUIRED(!test_type.is_member_function_pointer());
	KM_TEST_REQUIRED(test_type.is_object());
	KM_TEST_REQUIRED(test_type.is_aligned());
	KM_TEST_REQUIRED(test_type.is_default_constructible());
	KM_TEST_REQUIRED(test_type.is_copy_constructible());
	KM_TEST_REQUIRED(test_type.is_move_constructible());
	KM_TEST_REQUIRED(test_type.is_destructible());
	KM_TEST_REQUIRED(test_type.is_copy_assignable());
	KM_TEST_REQUIRED(test_type.is_move_assignable());
	KM_TEST_REQUIRED(test_type.get_size() == sizeof(Type));
	KM_TEST_REQUIRED(test_type.get_alignment() == alignof(Type));
	KM_TEST_REQUIRED(test_type.get_pointee_type() == query_cvr_type<std::remove_pointer_t<Type>>());
	KM_TEST_REQUIRED(test_type.can_be_dereferenced() == (traits::is_object_pointer_v<Type> && !std::is_void_v<std::remove_pointer_t<Type>>));
	KM_TEST_REQUIRED(!test_type.get_underlying_type().is_valid());
	KM_TEST_REQUIRED(!test_type.get_return_type().is_valid());
	KM_TEST_REQUIRED(test_type.get_argument_types().is_empty());
	KM_TEST_REQUIRED(!test_type.get_element_type().is_valid());
	KM_TEST_REQUIRED(test_type.get_extent() == 0);
	KM_TEST_REQUIRED(test_type.get_rank() == 0);
	KM_TEST_REQUIRED(!test_type.can_access_elements());
}
KM_TYPED_TEST_INSTANCE(km_rtti_type_cpp_types_properties_pointer, int*)
KM_TYPED_TEST_INSTANCE(km_rtti_type_cpp_types_properties_pointer, void*)
KM_TYPED_TEST_INSTANCE(km_rtti_type_cpp_types_properties_pointer, bool(*)(int))

// Test that the info provided by query_type<T>() for enum types is correct.
KM_TYPED_TEST(km_rtti_type_cpp_types_properties_enum, "km/rtti/type/cpp_types_properties/enum", Type)
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	type const test_type = query_type<Type>();

	KM_TEST_REQUIRED(test_type.is_valid());
	KM_TEST_REQUIRED(!test_type.is_void());
	KM_TEST_REQUIRED(!test_type.is_arithmetic());
	KM_TEST_REQUIRED(!test_type.is_pointer());
	KM_TEST_REQUIRED(!test_type.is_object_pointer());
	KM_TEST_REQUIRED(!test_type.is_function_pointer());
	KM_TEST_REQUIRED(test_type.is_enum());
	KM_TEST_REQUIRED(!test_type.is_class());
	KM_TEST_REQUIRED(!test_type.is_union());
	KM_TEST_REQUIRED(!test_type.is_function());
	KM_TEST_REQUIRED(!test_type.is_array());
	KM_TEST_REQUIRED(!test_type.is_bounded_array());
	KM_TEST_REQUIRED(!test_type.is_unbounded_array());
	KM_TEST_REQUIRED(!test_type.is_member_pointer());
	KM_TEST_REQUIRED(!test_type.is_member_object_pointer());
	KM_TEST_REQUIRED(!test_type.is_member_function_pointer());
	KM_TEST_REQUIRED(test_type.is_object());
	KM_TEST_REQUIRED(test_type.is_aligned());
	KM_TEST_REQUIRED(test_type.is_default_constructible());
	KM_TEST_REQUIRED(test_type.is_copy_constructible());
	KM_TEST_REQUIRED(test_type.is_move_constructible());
	KM_TEST_REQUIRED(test_type.is_destructible());
	KM_TEST_REQUIRED(test_type.is_copy_assignable());
	KM_TEST_REQUIRED(test_type.is_move_assignable());
	KM_TEST_REQUIRED(test_type.get_size() == sizeof(Type));
	KM_TEST_REQUIRED(test_type.get_alignment() == alignof(Type));
	KM_TEST_REQUIRED(!test_type.get_pointee_type().is_valid());
	KM_TEST_REQUIRED(!test_type.can_be_dereferenced());
	KM_TEST_REQUIRED(test_type.get_underlying_type() == query_type<std::underlying_type_t<Type>>());
	KM_TEST_REQUIRED(!test_type.get_return_type().is_valid());
	KM_TEST_REQUIRED(test_type.get_argument_types().is_empty());
	KM_TEST_REQUIRED(!test_type.get_element_type().is_valid());
	KM_TEST_REQUIRED(test_type.get_extent() == 0);
	KM_TEST_REQUIRED(test_type.get_rank() == 0);
	KM_TEST_REQUIRED(!test_type.can_access_elements());
}
KM_TYPED_TEST_INSTANCE(km_rtti_type_cpp_types_properties_enum, simple_enum)

// Test that the info provided by query_type<T>() for function types is correct.
KM_TYPED_TEST(km_rtti_type_cpp_types_properties_function, "km/rtti/type/cpp_types_properties/function", Type)
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	type const test_type = query_type<Type>();

	KM_TEST_REQUIRED(test_type.is_valid());
	KM_TEST_REQUIRED(!test_type.is_void());
	KM_TEST_REQUIRED(!test_type.is_arithmetic());
	KM_TEST_REQUIRED(!test_type.is_pointer());
	KM_TEST_REQUIRED(!test_type.is_object_pointer());
	KM_TEST_REQUIRED(!test_type.is_function_pointer());
	KM_TEST_REQUIRED(!test_type.is_enum());
	KM_TEST_REQUIRED(!test_type.is_class());
	KM_TEST_REQUIRED(!test_type.is_union());
	KM_TEST_REQUIRED(test_type.is_function());
	KM_TEST_REQUIRED(!test_type.is_array());
	KM_TEST_REQUIRED(!test_type.is_bounded_array());
	KM_TEST_REQUIRED(!test_type.is_unbounded_array());
	KM_TEST_REQUIRED(!test_type.is_member_pointer());
	KM_TEST_REQUIRED(!test_type.is_member_object_pointer());
	KM_TEST_REQUIRED(!test_type.is_member_function_pointer());
	KM_TEST_REQUIRED(!test_type.is_object());
	KM_TEST_REQUIRED(!test_type.is_aligned());
	KM_TEST_REQUIRED(!test_type.is_default_constructible());
	KM_TEST_REQUIRED(!test_type.is_copy_constructible());
	KM_TEST_REQUIRED(!test_type.is_move_constructible());
	KM_TEST_REQUIRED(!test_type.is_destructible());
	KM_TEST_REQUIRED(!test_type.is_copy_assignable());
	KM_TEST_REQUIRED(!test_type.is_move_assignable());
	KM_TEST_REQUIRED(test_type.get_size() == 0);
	KM_TEST_REQUIRED(test_type.get_alignment() == 0);
	KM_TEST_REQUIRED(!test_type.get_pointee_type().is_valid());
	KM_TEST_REQUIRED(!test_type.can_be_dereferenced());
	KM_TEST_REQUIRED(!test_type.get_underlying_type().is_valid());
	using function_traits = traits::function_traits<std::decay_t<Type>>;
	KM_TEST_REQUIRED(test_type.get_return_type() == query_cvr_type<typename function_traits::return_type>());
	KM_TEST_REQUIRED(are_spans_equal(test_type.get_argument_types(), to_const_span(type_list_to_cvr_type_vector(typename function_traits::argument_types{}))));
	KM_TEST_REQUIRED(!test_type.get_element_type().is_valid());
	KM_TEST_REQUIRED(test_type.get_extent() == 0);
	KM_TEST_REQUIRED(test_type.get_rank() == 0);
	KM_TEST_REQUIRED(!test_type.can_access_elements());
}
KM_TYPED_TEST_INSTANCE(km_rtti_type_cpp_types_properties_function, bool(int))

// Test that the info provided by query_type<T>() for array types is correct.
KM_TYPED_TEST(km_rtti_type_cpp_types_properties_bounded_array, "km/rtti/type/cpp_types_properties/bounded_array", Type)
{
	static_assert(traits::is_bounded_array_v<Type>);
	using element_type = std::remove_all_extents_t<Type>;

	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	type const test_type = query_type<Type>();
	KM_TEST_REQUIRED(test_type.is_valid());
	KM_TEST_REQUIRED(!test_type.is_void());
	KM_TEST_REQUIRED(!test_type.is_arithmetic());
	KM_TEST_REQUIRED(!test_type.is_pointer());
	KM_TEST_REQUIRED(!test_type.is_object_pointer());
	KM_TEST_REQUIRED(!test_type.is_function_pointer());
	KM_TEST_REQUIRED(!test_type.is_enum());
	KM_TEST_REQUIRED(!test_type.is_class());
	KM_TEST_REQUIRED(!test_type.is_union());
	KM_TEST_REQUIRED(!test_type.is_function());
	KM_TEST_REQUIRED(test_type.is_array());
	KM_TEST_REQUIRED(test_type.is_bounded_array());
	KM_TEST_REQUIRED(!test_type.is_unbounded_array());
	KM_TEST_REQUIRED(!test_type.is_member_pointer());
	KM_TEST_REQUIRED(!test_type.is_member_object_pointer());
	KM_TEST_REQUIRED(!test_type.is_member_function_pointer());
	KM_TEST_REQUIRED(test_type.is_object());
	KM_TEST_REQUIRED(test_type.is_aligned());
	// In C++, array types aren't copy/move constructible/assignable; however, RTTI ties them to the element type.
	KM_TEST_REQUIRED(test_type.is_default_constructible() == std::is_default_constructible_v<element_type>);
	KM_TEST_REQUIRED(test_type.is_copy_constructible() == std::is_copy_constructible_v<element_type>);
	KM_TEST_REQUIRED(test_type.is_move_constructible() == std::is_move_constructible_v<element_type>);
	// Native abstract types are non-destructible in RTTI, which also prevents them from being created.
	KM_TEST_REQUIRED(test_type.is_destructible() == std::is_destructible_v<element_type> && !std::is_abstract_v<element_type>);
	KM_TEST_REQUIRED(test_type.is_copy_assignable() == std::is_copy_assignable_v<element_type>);
	KM_TEST_REQUIRED(test_type.is_move_assignable() == std::is_move_assignable_v<element_type>);
	KM_TEST_REQUIRED(test_type.get_size() == sizeof(Type));
	KM_TEST_REQUIRED(test_type.get_alignment() == alignof(Type));
	KM_TEST_REQUIRED(!test_type.get_pointee_type().is_valid());
	KM_TEST_REQUIRED(!test_type.can_be_dereferenced());
	KM_TEST_REQUIRED(!test_type.get_underlying_type().is_valid());
	KM_TEST_REQUIRED(!test_type.get_return_type().is_valid());
	KM_TEST_REQUIRED(test_type.get_argument_types().is_empty());
	KM_TEST_REQUIRED(test_type.get_element_type() == query_type<std::remove_extent_t<Type>>());
	KM_TEST_REQUIRED(test_type.get_extent() == std::extent_v<Type>);
	KM_TEST_REQUIRED(test_type.get_rank() == std::rank_v<Type>);
	KM_TEST_REQUIRED(test_type.can_access_elements());
}
KM_TYPED_TEST_INSTANCE(km_rtti_type_cpp_types_properties_bounded_array, int[3])
KM_TYPED_TEST_INSTANCE(km_rtti_type_cpp_types_properties_bounded_array, float[5][4])

// Test that the info provided by query_type<T>() for array types is correct.
KM_TYPED_TEST(km_rtti_type_cpp_types_properties_unbounded_array, "km/rtti/type/cpp_types_properties/unbounded_array", Type)
{
	static_assert(traits::is_unbounded_array_v<Type>);

	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	type const test_type = query_type<Type>();
	KM_TEST_REQUIRED(test_type.is_valid());
	KM_TEST_REQUIRED(!test_type.is_void());
	KM_TEST_REQUIRED(!test_type.is_arithmetic());
	KM_TEST_REQUIRED(!test_type.is_pointer());
	KM_TEST_REQUIRED(!test_type.is_object_pointer());
	KM_TEST_REQUIRED(!test_type.is_function_pointer());
	KM_TEST_REQUIRED(!test_type.is_enum());
	KM_TEST_REQUIRED(!test_type.is_class());
	KM_TEST_REQUIRED(!test_type.is_union());
	KM_TEST_REQUIRED(!test_type.is_function());
	KM_TEST_REQUIRED(test_type.is_array());
	KM_TEST_REQUIRED(!test_type.is_bounded_array());
	KM_TEST_REQUIRED(test_type.is_unbounded_array());
	KM_TEST_REQUIRED(!test_type.is_member_pointer());
	KM_TEST_REQUIRED(!test_type.is_member_object_pointer());
	KM_TEST_REQUIRED(!test_type.is_member_function_pointer());
	// Due to being incomplete types, RTTI treats them as non-object types, which means non-constructible, non-destructible and non-assignable as well.
	KM_TEST_REQUIRED(!test_type.is_object());
	KM_TEST_REQUIRED(!test_type.is_aligned());
	KM_TEST_REQUIRED(!test_type.is_default_constructible());
	KM_TEST_REQUIRED(!test_type.is_copy_constructible());
	KM_TEST_REQUIRED(!test_type.is_move_constructible());
	KM_TEST_REQUIRED(!test_type.is_destructible());
	KM_TEST_REQUIRED(!test_type.is_copy_assignable());
	KM_TEST_REQUIRED(!test_type.is_move_assignable());
	KM_TEST_REQUIRED(test_type.get_size() == 0);
	KM_TEST_REQUIRED(test_type.get_alignment() == alignof(Type));
	KM_TEST_REQUIRED(!test_type.get_pointee_type().is_valid());
	KM_TEST_REQUIRED(!test_type.can_be_dereferenced());
	KM_TEST_REQUIRED(!test_type.get_underlying_type().is_valid());
	KM_TEST_REQUIRED(!test_type.get_return_type().is_valid());
	KM_TEST_REQUIRED(test_type.get_argument_types().is_empty());
	KM_TEST_REQUIRED(test_type.get_element_type() == query_type<std::remove_extent_t<Type>>());
	KM_TEST_REQUIRED(test_type.get_extent() == 0);
	KM_TEST_REQUIRED(test_type.get_rank() == std::rank_v<Type>);
	KM_TEST_REQUIRED(!test_type.can_access_elements());
}
KM_TYPED_TEST_INSTANCE(km_rtti_type_cpp_types_properties_unbounded_array, int[])
KM_TYPED_TEST_INSTANCE(km_rtti_type_cpp_types_properties_unbounded_array, float[][4])

//! @brief Struct used as base class for RTTI unit tests.
class base_class_a
{
	friend void _rtti_base_class_a(extensions::cpp_type_info_extender<base_class_a>&);

public:
	void a(char = 'c') {}

private:
	double m_a;
};

KM_RTTI_EXTEND_CPP_TYPE(base_class_a, t_extender) { _rtti_base_class_a(t_extender); }
void _rtti_base_class_a(extensions::cpp_type_info_extender<base_class_a>& t_extender)
{
	t_extender.add_data<default_data::label>("Base struct A");
	t_extender.add_data<default_data::description>("Base struct for RTTI unit tests.");

	t_extender.add_variable<&base_class_a::m_a>("a"_sv);

	if (auto function_extender = t_extender.add_function<&base_class_a::a>("a"_sv))
	{
		function_extender.get_next_formal_argument().set_default_value(std::in_place_type<char>, 'c');
	}
}

//! @brief Struct used as base class for RTTI unit tests.
class base_class_b
{
	friend void _rtti_base_class_b(extensions::cpp_type_info_extender<base_class_b>&);

public:
	void b(int, int const& = 2) {}

private:
	float m_b;
};

KM_RTTI_EXTEND_CPP_TYPE(base_class_b, t_extender) { _rtti_base_class_b(t_extender); }
void _rtti_base_class_b(extensions::cpp_type_info_extender<base_class_b>& t_extender)
{
	t_extender.add_data<default_data::label>("Base struct B");
	t_extender.add_data<default_data::description>("Base struct for RTTI unit tests.");

	t_extender.add_variable<&base_class_b::m_b>("b"_sv);

	if (auto function_extender = t_extender.add_function<&base_class_b::b>("b"_sv))
	{
		function_extender.get_next_formal_argument();
		function_extender.get_next_formal_argument().set_default_value(std::in_place_type<int>, 2);
	}
}

//! @brief Derived struct for RTTI unit tests.
class derived_class : public base_class_a, public base_class_b
{
	friend void _rtti_derived_class(extensions::cpp_type_info_extender<derived_class>&);

public:
	void b(int) {}
	void b(bool const&) {}
	void c() {}
	void d(base_class_a) {}
	void e(base_class_a&) {}
	void f(base_class_a const&) {}

private:
	int m_b;
	bool m_c;
};

KM_RTTI_EXTEND_CPP_TYPE(derived_class, t_extender) { _rtti_derived_class(t_extender); }
void _rtti_derived_class(extensions::cpp_type_info_extender<derived_class>& t_extender)
{
	t_extender.add_data<default_data::label>("Test Derived Struct");
	t_extender.add_data<default_data::description>("Derived struct for RTTI unit tests.");
	t_extender.set_base_classes<base_class_a, base_class_b>();

	t_extender.add_variable<&derived_class::m_b>("b"_sv);
	t_extender.add_variable<&derived_class::m_c>("c"_sv);

	t_extender.add_function<traits::get_overloaded_function<int>(&derived_class::b)>("b"_sv);
	t_extender.add_function<traits::get_overloaded_function<bool const&>(&derived_class::b)>("b"_sv);
	t_extender.add_function<&derived_class::c>("c"_sv);
	t_extender.add_function<&derived_class::d>("d"_sv);
	t_extender.add_function<&derived_class::e>("e"_sv);
	t_extender.add_function<&derived_class::f>("f"_sv);
}

// Test that it's possible to add base types info for T and that the info can be retrieved correctly.
KM_TEST("km/rtti/type/base_classes")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	type const type_derived_class = query_type<derived_class>();
	KM_TEST_REQUIRED(type_derived_class.get_base_classes_count() == 2);
	KM_TEST_REQUIRED(type_derived_class.get_base_class(0) == query_type<base_class_a>());
	KM_TEST_REQUIRED(type_derived_class.get_base_class(1) == query_type<base_class_b>());
}

// Test that upcasting/downcasting works properly for types with base classes info.
KM_TEST("km/rtti/type/upcast_downcast")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	derived_class derived;
	KM_TEST_REQUIRED(query_type<derived_class>().upcast(query_type<base_class_a>(), &derived) == &static_cast<base_class_a&>(derived));
	KM_TEST_REQUIRED(query_type<base_class_a>().downcast(query_type<derived_class>(), &static_cast<base_class_a&>(derived)) == &derived);
	KM_TEST_REQUIRED(query_type<derived_class>().upcast(query_type<base_class_b>(), &derived) == &static_cast<base_class_b&>(derived));
	KM_TEST_REQUIRED(query_type<base_class_b>().downcast(query_type<derived_class>(), &static_cast<base_class_b&>(derived)) == &derived);

	// Const-ness should not make a difference.
	derived_class const derived_const{};
	KM_TEST_REQUIRED(query_type<derived_class>().upcast(query_type<base_class_a>(), &derived_const) == &static_cast<base_class_a const&>(derived_const));
	KM_TEST_REQUIRED(query_type<base_class_a>().downcast(query_type<derived_class>(), &static_cast<base_class_a const&>(derived_const)) == &derived_const);
	KM_TEST_REQUIRED(query_type<derived_class>().upcast(query_type<base_class_b>(), &derived_const) == &static_cast<base_class_b const&>(derived_const));
	KM_TEST_REQUIRED(query_type<base_class_b>().downcast(query_type<derived_class>(), &static_cast<base_class_b const&>(derived_const)) == &derived_const);
}

// Test that reflected variables can be retrieved by name using the find_variable() method.
// By default, base classes are ignored.
KM_TEST("km/rtti/type/find_variable")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	// 'double base_class_a::m_a' is the first reflected variable.
	variable result = query_type<base_class_a>().find_variable("a"_sv);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<base_class_a>().get_variable(0));

	// 'float base_class_b::m_b' is the first reflected variable.
	result = query_type<base_class_b>().find_variable("b"_sv);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<base_class_b>().get_variable(0));

	// 'int derived_class::m_b' is the first reflected variable.
	result = query_type<derived_class>().find_variable("b"_sv);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_variable(0));

	// 'bool derived_class::m_c' is the second reflected variable.
	result = query_type<derived_class>().find_variable("c"_sv);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_variable(1));

	// derived_class has no variable named 'd'.
	result = query_type<derived_class>().find_variable("d"_sv);
	KM_TEST_REQUIRED(!result.is_valid());

	// derived_class has no variable named 'a' (one exists in a base class but it's ignored).
	result = query_type<derived_class>().find_variable("a"_sv);
	KM_TEST_REQUIRED(!result.is_valid());
}

// Test that reflected variables can be retrieved by name using the find_variable() method.
// With base_classes, variables in the base classes will be considered.
KM_TEST("km/rtti/type/find_variable_base_classes")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	// The returned variable should be 'double base_class_a::m_a'.
	variable const result = query_type<derived_class>().find_variable("a"_sv, lookup_option::base_classes);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<base_class_a>().get_variable(0));
}

// Test that reflected variables can be retrieved by name using the find_variables() method.
KM_TEST("km/rtti/type/find_variables")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	// 'double base_class_a::m_a' is the first reflected variable.
	std::vector<variable> result = query_type<base_class_a>().find_variables("a"_sv);
	KM_TEST_REQUIRED(are_spans_equal(to_const_span(result), to_const_span(std::array<variable, 1>{
		query_type<base_class_a>().get_variable(0)
	})));

	// 'float base_class_b::m_b' is the first reflected variable.
	result = query_type<base_class_b>().find_variables("b"_sv);
	KM_TEST_REQUIRED(are_spans_equal(to_const_span(result), to_const_span(std::array<variable, 1>{
		query_type<base_class_b>().get_variable(0)
	})));

	// 'int derived_class::m_b' is the first reflected function.
	result = query_type<derived_class>().find_variables("b"_sv);
	KM_TEST_REQUIRED(are_spans_equal(to_const_span(result), to_const_span(std::array<variable, 1>{
		query_type<derived_class>().get_variable(0)
	})));
	// 'float base_class_b::m_b' is not returned unless base_classes is used.
	result = query_type<derived_class>().find_variables("b"_sv, lookup_option::base_classes);
	KM_TEST_REQUIRED(are_spans_equal(to_const_span(result), to_const_span(std::array<variable, 2>{
		query_type<derived_class>().get_variable(0),
		query_type<base_class_b>().get_variable(0)
	})));

	// 'bool derived_class::m_c' is the second reflected function.
	result = query_type<derived_class>().find_variables("c"_sv);
	KM_TEST_REQUIRED(are_spans_equal(to_const_span(result), to_const_span(std::array<variable, 1>{
		query_type<derived_class>().get_variable(1)
	})));

	// derived_class has no variable named 'd'.
	result = query_type<derived_class>().find_variables("d"_sv);
	KM_TEST_REQUIRED(result.empty());

	// derived_class has no variable named 'a' (one exists in a base class but it's ignored).
	result = query_type<derived_class>().find_variables("a"_sv);
	KM_TEST_REQUIRED(result.empty());
	// With base_classes we should get the variable named 'a' from the base class.
	result = query_type<derived_class>().find_variables("a"_sv, lookup_option::base_classes);
	KM_TEST_REQUIRED(are_spans_equal(to_const_span(result), to_const_span(std::array<variable, 1>{
		query_type<base_class_a>().get_variable(0)
	})));
}

// Test that reflected functions can be retrieved by name using the find_function() method.
// By default, base classes are ignored.
KM_TEST("km/rtti/type/find_function")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	// 'void base_class_a::a(char)' is the first reflected function.
	function result = query_type<base_class_a>().find_function("a"_sv);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<base_class_a>().get_function(0));

	// 'void base_class_b::b(int, int const&)' is the first reflected function.
	result = query_type<base_class_b>().find_function("b"_sv);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<base_class_b>().get_function(0));

	// 'void derived_class::b(int)' is the first reflected function.
	// 'void derived_class::b(bool const&)' is the second reflected function,
	// which is 'hidden' by the first one due to having the same name.
	result = query_type<derived_class>().find_function("b"_sv);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(0));

	// 'void derived_class::c()' is the third reflected function.
	result = query_type<derived_class>().find_function("c"_sv);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(2));

	// 'void derived_class::d(derived_class)' is the fourth reflected function.
	result = query_type<derived_class>().find_function("d"_sv);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(3));

	// 'void derived_class::f(derived_class&)' is the fifth reflected function.
	result = query_type<derived_class>().find_function("e"_sv);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(4));

	// 'void derived_class::f(derived_class const&)' is the sixth reflected function.
	result = query_type<derived_class>().find_function("f"_sv);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(5));

	// derived_class has no function named 'g'.
	result = query_type<derived_class>().find_function("g"_sv);
	KM_TEST_REQUIRED(!result.is_valid());

	// derived_class has no function named 'a' (one exists in a base class but it's ignored).
	result = query_type<derived_class>().find_function("a"_sv);
	KM_TEST_REQUIRED(!result.is_valid());
}

// Test that reflected functions can be retrieved by name using the find_function() method.
// With base_classes, functions/methods in the base classes will be considered.
KM_TEST("km/rtti/type/find_function_base_classes")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	// The returned function should be 'void base_class_a::a(char)'.
	function result = query_type<derived_class>().find_function("a"_sv, lookup_option::base_classes);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<base_class_a>().get_function(0));

	// base_class_b has a function named 'b', but it's hidden by the homonymous functions in derived_class.
	result = query_type<derived_class>().find_function("b"_sv, lookup_option::base_classes);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(0));
}

// Test that reflected functions can be retrieved by name and argument types using the find_function() method.
// When formal arguments types are provided, only functions whose signature matches exactly will be returned.
KM_TEST("km/rtti/type/find_function_formal_arguments")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	// 'void base_class_a::a(char)'
	function result = query_type<base_class_a>().find_function("a"_sv, to_span(make_cvr_type_array<char>()));
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<base_class_a>().get_function(0));
	// base_classes is required in order to find the function from a derived class.
	result = query_type<derived_class>().find_function("a"_sv, to_span(make_cvr_type_array<char>()));
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("a"_sv, to_span(make_cvr_type_array<char>()), lookup_option::base_classes);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<base_class_a>().get_function(0));

	// 'void base_class_a::b(int, int const&)'.
	result = query_type<base_class_b>().find_function("b"_sv, to_span(make_cvr_type_array<int, int const&>()));
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<base_class_b>().get_function(0));
	// base_classes is required in order to find the function from a derived class.
	// Note that there's no b(int, int const&) in derived_class.
	result = query_type<derived_class>().find_function("b"_sv, to_span(make_cvr_type_array<int, int const&>()));
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("b"_sv, to_span(make_cvr_type_array<int, int const&>()), lookup_option::base_classes);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<base_class_b>().get_function(0));

	// 'void derived_class::b(int)'.
	result = query_type<derived_class>().find_function("b"_sv, to_span(make_cvr_type_array<int>()));
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(0));
	// 'void derived_class::b(bool const&)' can be selected by supplying the correct parameter types.
	result = query_type<derived_class>().find_function("b"_sv, to_span(make_cvr_type_array<bool const&>()));
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(1));

	// 'void derived_class::c()'.
	result = query_type<derived_class>().find_function("c"_sv, to_span(make_cvr_type_array<>()));
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(2));

	// Supplying more parameters makes the search fail.
	result = query_type<derived_class>().find_function("c"_sv, to_span(make_cvr_type_array<bool>()));
	KM_TEST_REQUIRED(!result.is_valid());

	// Also supplying less parameters makes the search fail, even in case of default arguments (they are ignored without the default_arguments option).
	result = query_type<derived_class>().find_function("d"_sv, to_span(make_cvr_type_array<>()));
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<base_class_a>().find_function("a"_sv, to_span(make_cvr_type_array<>()));
	KM_TEST_REQUIRED(!result.is_valid());

	// Mismatching cvr-qualifiers make the search fail.
	result = query_type<base_class_b>().find_function("b"_sv, to_span(make_cvr_type_array<int, int&>()));
	KM_TEST_REQUIRED(!result.is_valid());

	// Mismatching types make the search fail.
	result = query_type<base_class_b>().find_function("b"_sv, to_span(make_cvr_type_array<long int, int const&>()));
	KM_TEST_REQUIRED(!result.is_valid());
}

// Test that reflected functions can be retrieved by name and argument types using the find_function() method.
// When actual arguments types are provided, certain type conversions will be applied when matching function signatures.
KM_TEST("km/rtti/type/find_function_actual_arguments")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	// Formal parameters by value will accept anything of the same type as the argument, as long as it's not volatile-qualified.
	function result = query_type<derived_class>().find_function("d"_sv, to_span(make_cvr_type_array<base_class_a>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(3));
	result = query_type<derived_class>().find_function("d"_sv, to_span(make_cvr_type_array<base_class_a const>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(3));
	result = query_type<derived_class>().find_function("d"_sv, to_span(make_cvr_type_array<base_class_a volatile>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("d"_sv, to_span(make_cvr_type_array<base_class_a const volatile>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("d"_sv, to_span(make_cvr_type_array<base_class_a&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(3));
	result = query_type<derived_class>().find_function("d"_sv, to_span(make_cvr_type_array<base_class_a const&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(3));
	result = query_type<derived_class>().find_function("d"_sv, to_span(make_cvr_type_array<base_class_a volatile&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("d"_sv, to_span(make_cvr_type_array<base_class_a const volatile&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("d"_sv, to_span(make_cvr_type_array<base_class_a &&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(3));
	result = query_type<derived_class>().find_function("d"_sv, to_span(make_cvr_type_array<base_class_a const&&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(3));
	result = query_type<derived_class>().find_function("d"_sv, to_span(make_cvr_type_array<base_class_a volatile&&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("d"_sv, to_span(make_cvr_type_array<base_class_a const volatile&&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());

	// This scenario would cause slicing of the actual argument because the argument is passed by value. But it's allowed.
	// The observation above about volatile-qualified types applies here as well.
	result = query_type<derived_class>().find_function("d"_sv, to_span(make_cvr_type_array<derived_class>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(3));
	result = query_type<derived_class>().find_function("d"_sv, to_span(make_cvr_type_array<derived_class const>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(3));
	result = query_type<derived_class>().find_function("d"_sv, to_span(make_cvr_type_array<derived_class volatile>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("d"_sv, to_span(make_cvr_type_array<derived_class const volatile>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("d"_sv, to_span(make_cvr_type_array<derived_class&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(3));
	result = query_type<derived_class>().find_function("d"_sv, to_span(make_cvr_type_array<derived_class const&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(3));
	result = query_type<derived_class>().find_function("d"_sv, to_span(make_cvr_type_array<derived_class volatile&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("d"_sv, to_span(make_cvr_type_array<derived_class const volatile&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("d"_sv, to_span(make_cvr_type_array<derived_class&&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(3));
	result = query_type<derived_class>().find_function("d"_sv, to_span(make_cvr_type_array<derived_class const&&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(3));
	result = query_type<derived_class>().find_function("d"_sv, to_span(make_cvr_type_array<derived_class volatile&&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("d"_sv, to_span(make_cvr_type_array<derived_class const volatile&&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());

	// Formal parameters passed by reference will accept actual types that are cv-convertible to the formal type, with the exception of actual arguments of volatile type.
	result = query_type<derived_class>().find_function("e"_sv, to_span(make_cvr_type_array<base_class_a>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(4));
	result = query_type<derived_class>().find_function("e"_sv, to_span(make_cvr_type_array<base_class_a const>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("e"_sv, to_span(make_cvr_type_array<base_class_a volatile>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("e"_sv, to_span(make_cvr_type_array<base_class_a const volatile>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("e"_sv, to_span(make_cvr_type_array<base_class_a&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(4));
	result = query_type<derived_class>().find_function("e"_sv, to_span(make_cvr_type_array<base_class_a const&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("e"_sv, to_span(make_cvr_type_array<base_class_a volatile&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("e"_sv, to_span(make_cvr_type_array<base_class_a const volatile&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("e"_sv, to_span(make_cvr_type_array<base_class_a&&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(4));
	result = query_type<derived_class>().find_function("e"_sv, to_span(make_cvr_type_array<base_class_a const&&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("e"_sv, to_span(make_cvr_type_array<base_class_a volatile&&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("e"_sv, to_span(make_cvr_type_array<base_class_a const volatile&&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());

	result = query_type<derived_class>().find_function("f"_sv, to_span(make_cvr_type_array<base_class_a>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(5));
	result = query_type<derived_class>().find_function("f"_sv, to_span(make_cvr_type_array<base_class_a const>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(5));
	result = query_type<derived_class>().find_function("f"_sv, to_span(make_cvr_type_array<base_class_a volatile>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("f"_sv, to_span(make_cvr_type_array<base_class_a const volatile>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("f"_sv, to_span(make_cvr_type_array<base_class_a&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(5));
	result = query_type<derived_class>().find_function("f"_sv, to_span(make_cvr_type_array<base_class_a const&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(5));
	result = query_type<derived_class>().find_function("f"_sv, to_span(make_cvr_type_array<base_class_a volatile&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("f"_sv, to_span(make_cvr_type_array<base_class_a const volatile&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("f"_sv, to_span(make_cvr_type_array<base_class_a&&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(5));
	result = query_type<derived_class>().find_function("f"_sv, to_span(make_cvr_type_array<base_class_a const&&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(5));
	result = query_type<derived_class>().find_function("f"_sv, to_span(make_cvr_type_array<base_class_a volatile&&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("f"_sv, to_span(make_cvr_type_array<base_class_a const volatile&&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());

	// Upcasting is allowed in case of formal parameters passed by reference. The actual type must be also also cv-convertible to the formal type.
	result = query_type<derived_class>().find_function("e"_sv, to_span(make_cvr_type_array<derived_class>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(4));
	result = query_type<derived_class>().find_function("e"_sv, to_span(make_cvr_type_array<derived_class const>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("e"_sv, to_span(make_cvr_type_array<derived_class volatile>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("e"_sv, to_span(make_cvr_type_array<derived_class const volatile>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("e"_sv, to_span(make_cvr_type_array<derived_class&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(4));
	result = query_type<derived_class>().find_function("e"_sv, to_span(make_cvr_type_array<derived_class const&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("e"_sv, to_span(make_cvr_type_array<derived_class volatile&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("e"_sv, to_span(make_cvr_type_array<derived_class const volatile&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("e"_sv, to_span(make_cvr_type_array<derived_class&&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(4));
	result = query_type<derived_class>().find_function("e"_sv, to_span(make_cvr_type_array<derived_class const&&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("e"_sv, to_span(make_cvr_type_array<derived_class volatile&&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("e"_sv, to_span(make_cvr_type_array<derived_class const volatile&&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());

	result = query_type<derived_class>().find_function("f"_sv, to_span(make_cvr_type_array<derived_class>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(5));
	result = query_type<derived_class>().find_function("f"_sv, to_span(make_cvr_type_array<derived_class const>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(5));
	result = query_type<derived_class>().find_function("f"_sv, to_span(make_cvr_type_array<derived_class volatile>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("f"_sv, to_span(make_cvr_type_array<derived_class const volatile>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("f"_sv, to_span(make_cvr_type_array<derived_class&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(5));
	result = query_type<derived_class>().find_function("f"_sv, to_span(make_cvr_type_array<derived_class const&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(5));
	result = query_type<derived_class>().find_function("f"_sv, to_span(make_cvr_type_array<derived_class volatile&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("f"_sv, to_span(make_cvr_type_array<derived_class const volatile&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("f"_sv, to_span(make_cvr_type_array<derived_class&&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(5));
	result = query_type<derived_class>().find_function("f"_sv, to_span(make_cvr_type_array<derived_class const&&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(5));
	result = query_type<derived_class>().find_function("f"_sv, to_span(make_cvr_type_array<derived_class volatile&&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("f"_sv, to_span(make_cvr_type_array<derived_class const volatile&&>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());

	// Unrelated types make the search fail regardless.
	result = query_type<derived_class>().find_function("d"_sv, to_span(make_cvr_type_array<int>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("e"_sv, to_span(make_cvr_type_array<int>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
	result = query_type<derived_class>().find_function("f"_sv, to_span(make_cvr_type_array<int>()), lookup_option::actual_arguments);
	KM_TEST_REQUIRED(!result.is_valid());
}

// Test that reflected functions can be retrieved by name and argument types using the find_function() method.
// With default_arguments it's possible to find a function by signature while omitting the type of arguments with a default value.
KM_TEST("km/rtti/type/find_function_default_arguments")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	// The char argument has a default value, so it can be omitted.
	function result = query_type<base_class_a>().find_function("a"_sv, to_span(make_cvr_type_array<>()), lookup_option::default_arguments);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<base_class_a>().get_function(0));
	// Omitting default_arguments makes the previous call fail.
	result = query_type<base_class_a>().find_function("a"_sv, to_span(make_cvr_type_array<>()));
	KM_TEST_REQUIRED(!result.is_valid());

	// The int const& argument has a default value, so it can be omitted.
	result = query_type<base_class_b>().find_function("b"_sv, to_span(make_cvr_type_array<int>()), lookup_option::default_arguments);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<base_class_b>().get_function(0));
	// Omitting default_arguments makes the previous call fail.
	result = query_type<base_class_b>().find_function("b"_sv, to_span(make_cvr_type_array<int>()));
	KM_TEST_REQUIRED(!result.is_valid());

	// There are two functions named 'b' that accept int (the overload in the base class has a default argument).
	// Even when using base_classes, the function in the derived class will be selected.
	result = query_type<derived_class>().find_function("b"_sv, to_span(make_cvr_type_array<int>()), lookup_option::base_classes | lookup_option::default_arguments);
	KM_TEST_REQUIRED(result.is_valid());
	KM_TEST_REQUIRED(result == query_type<derived_class>().get_function(0));
}

// Test that reflected functions can be retrieved by name using the find_functions() method.
KM_TEST("km/rtti/type/find_functions")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	// 'void base_class_a::a(char)' is the first reflected function.
	std::vector<function> result = query_type<base_class_a>().find_functions("a"_sv);
	KM_TEST_REQUIRED(are_spans_equal(to_const_span(result), to_const_span(std::array<function, 1>{
		query_type<base_class_a>().get_function(0)
	})));

	// 'void base_class_b::b(int, int const&)' is the first reflected function.
	result = query_type<base_class_b>().find_functions("b"_sv);
	KM_TEST_REQUIRED(are_spans_equal(to_const_span(result), to_const_span(std::array<function, 1>{
		query_type<base_class_b>().get_function(0)
	})));

	// 'void derived_class::b(int)' is the first reflected function.
	// 'void derived_class::b(bool const&)' is the second reflected function.
	result = query_type<derived_class>().find_functions("b"_sv);
	KM_TEST_REQUIRED(are_spans_equal(to_const_span(result), to_const_span(std::array<function, 2>{
		query_type<derived_class>().get_function(0),
		query_type<derived_class>().get_function(1)
	})));

	// With base_classes we also get 'void base_class_b::b(int, int const&)' from the base class.
	result = query_type<derived_class>().find_functions("b"_sv, lookup_option::base_classes);
	KM_TEST_REQUIRED(are_spans_equal(to_const_span(result), to_const_span(std::array<function, 3>{
		query_type<derived_class>().get_function(0),
		query_type<derived_class>().get_function(1),
		query_type<base_class_b>().get_function(0)
	})));

	// 'void derived_class::c()' is the third reflected function.
	result = query_type<derived_class>().find_functions("c"_sv);
	KM_TEST_REQUIRED(are_spans_equal(to_const_span(result), to_const_span(std::array<function, 1>{
		query_type<derived_class>().get_function(2)
	})));

	// 'void derived_class::d(derived_class)' is the fourth reflected function.
	result = query_type<derived_class>().find_functions("d"_sv);
	KM_TEST_REQUIRED(are_spans_equal(to_const_span(result), to_const_span(std::array<function, 1>{
		query_type<derived_class>().get_function(3)
	})));

	// 'void derived_class::e(derived_class&)' is the fifth reflected function.
	result = query_type<derived_class>().find_functions("e"_sv);
	KM_TEST_REQUIRED(are_spans_equal(to_const_span(result), to_const_span(std::array<function, 1>{
		query_type<derived_class>().get_function(4)
	})));

	// 'void derived_class::f(derived_class const&)' is the sixth reflected function.
	result = query_type<derived_class>().find_functions("f"_sv);
	KM_TEST_REQUIRED(are_spans_equal(to_const_span(result), to_const_span(std::array<function, 1>{
		query_type<derived_class>().get_function(5)
	})));

	// derived_class has no function named 'g'.
	result = query_type<derived_class>().find_functions("g"_sv);
	KM_TEST_REQUIRED(result.empty());

	// derived_class has no function named 'a' (one exists in a base class but it's ignored without base_classes).
	result = query_type<derived_class>().find_functions("a"_sv);
	KM_TEST_REQUIRED(result.empty());
	// With base_classes we should get the function named 'a' from the base class.
	result = query_type<derived_class>().find_functions("a"_sv, lookup_option::base_classes);
	KM_TEST_REQUIRED(are_spans_equal(to_const_span(result), to_const_span(std::array<function, 1>{
		query_type<base_class_a>().get_function(0)
	})));
}

//! @brief Class with custom non-default constructors and converters for RTTI unit tests.
class constructors_converters
{
public:
	//! @brief Custom constructor.
	explicit constructors_converters(int t_a, float t_b) :
		m_a{ t_a },
		m_b{ t_b }
	{
	}

	//! @brief Non-converting constructor.
	explicit constructors_converters(int t_a) :
		m_a{ t_a },
		m_b{}
	{
	}

	//! @brief Converting constructor.
	constructors_converters(float t_b) :
		m_a{},
		m_b{ t_b }
	{
	}

	//! @brief Static member function acting as non-converting constructor.
	static constructors_converters static_constructor(float t_b)
	{
		return constructors_converters{ t_b * .5f };
	}

	//! @brief Static member function acting as converting constructor.
	static constructors_converters static_converting_constructor(float t_b)
	{
		return constructors_converters{ t_b * 2.f };
	}

	int get_a() const { return m_a; }
	float get_b() const { return m_b; }

	//! @brief Conversion operator.
	explicit operator bool() const { return (m_a != 0) || (m_b != 0.f); }

	//! @brief Conversion operator as external member function.
	static bool external_bool_converter(constructors_converters const& t_this)
	{
		return (t_this.m_a == 1) && (t_this.m_b == 1.f);
	}

private:
	int m_a;
	float m_b;
};

KM_RTTI_EXTEND_CPP_TYPE(constructors_converters, t_extender)
{
	if (auto constructor_extender = t_extender.add_constructor<int, float>("constructor.int.float"_sv))
	{
		constructor_extender.get_next_formal_argument("a"_sv);
		constructor_extender.get_next_formal_argument("b"_sv);
	}

	if (auto constructor_extender = t_extender.add_constructor<int>("constructor.int"_sv))
	{
		constructor_extender.get_next_formal_argument("a"_sv);
	}

	if (auto constructor_extender = t_extender.add_constructor<float>("constructor.float"_sv))
	{
		constructor_extender.mark_as_converter();
		constructor_extender.get_next_formal_argument("b"_sv);
	}

	if (auto constructor_extender = t_extender.add_static_function<&constructors_converters::static_constructor>("static_constructor"_sv))
	{
		constructor_extender.get_next_formal_argument("b"_sv);
	}

	if (auto constructor_extender = t_extender.add_static_function<&constructors_converters::static_converting_constructor>("static_converting_constructor"_sv))
	{
		constructor_extender.mark_as_converter();
		constructor_extender.get_next_formal_argument("b"_sv);
	}

	t_extender.add_function<&constructors_converters::get_a>("get_a"_sv);
	t_extender.add_function<&constructors_converters::get_b>("get_b"_sv);

	if (auto function_extender = t_extender.add_function<&constructors_converters::operator bool>("operator bool"_sv))
	{
		function_extender.mark_as_converter();
	}

	if (auto function_extender = t_extender.add_function<&constructors_converters::external_bool_converter>("external_bool_converter"_sv))
	{
		function_extender.mark_as_converter();
	}
}

// Test that constructor functions are reflected correctly and can be retrieved with get_constructors().
KM_TEST("km/rtti/type/constructors")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	type const type_constructors_converters = query_type<constructors_converters>();
	cvr_type const cvr_type_constructors_converters = query_cvr_type<constructors_converters>();
	std::vector<function> const constructors = type_constructors_converters.get_constructors();
	KM_TEST_REQUIRED(constructors.size() == 5);

	{
		// constructors_converters(int, float)
		function const constructor = constructors[0];
		KM_TEST_REQUIRED(constructor.is_valid());
		KM_TEST_REQUIRED(constructor.get_name() == "constructor.int.float"_sv);
		KM_TEST_REQUIRED(constructor.is_invocable());
		KM_TEST_REQUIRED(!constructor.is_global());
		KM_TEST_REQUIRED(constructor.is_member());
		KM_TEST_REQUIRED(constructor.is_static_member());
		KM_TEST_REQUIRED(!constructor.is_const());
		KM_TEST_REQUIRED(constructor.get_object_type() == type_constructors_converters);
		KM_TEST_REQUIRED(constructor.get_object_cv_type() == cvr_type_constructors_converters);
		KM_TEST_REQUIRED(constructor.get_return_type() == cvr_type_constructors_converters);
		KM_TEST_REQUIRED(constructor.get_formal_arguments_count() == 2);
		KM_TEST_REQUIRED(constructor.get_formal_argument(0).get_name() == "a"_sv);
		KM_TEST_REQUIRED(constructor.get_formal_argument(0).get_type() == query_cvr_type<int>());
		KM_TEST_REQUIRED(constructor.get_formal_argument(0).get_default_value().is_empty());
		KM_TEST_REQUIRED(constructor.get_formal_argument(1).get_name() == "b"_sv);
		KM_TEST_REQUIRED(constructor.get_formal_argument(1).get_type() == query_cvr_type<float>());
		KM_TEST_REQUIRED(constructor.get_formal_argument(1).get_default_value().is_empty());
		KM_TEST_REQUIRED(constructor.get_formal_argument(2).get_name().empty());
		KM_TEST_REQUIRED(!constructor.get_formal_argument(2).get_type().is_valid());
		KM_TEST_REQUIRED(constructor.get_formal_argument(2).get_default_value().is_empty());

		// Try invoking the constructor.
		std::optional<object> const result = constructor.invoke(to_span(make_object_array_by_copy(67, 8.15f)));
		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result->get_cvr_type() == query_cvr_type<constructors_converters>());
		constructors_converters const* const result_value = static_cast<constructors_converters*>(result->get_raw_pointer());
		KM_TEST_REQUIRED(result_value->get_a() == 67);
		KM_TEST_REQUIRED(result_value->get_b() == 8.15f);
	}

	{
		// constructors_converters(int)
		function const constructor = constructors[1];
		KM_TEST_REQUIRED(constructor.is_valid());
		KM_TEST_REQUIRED(constructor.get_name() == "constructor.int"_sv);
		KM_TEST_REQUIRED(constructor.is_invocable());
		KM_TEST_REQUIRED(!constructor.is_global());
		KM_TEST_REQUIRED(constructor.is_member());
		KM_TEST_REQUIRED(constructor.is_static_member());
		KM_TEST_REQUIRED(!constructor.is_const());
		KM_TEST_REQUIRED(constructor.get_object_type() == type_constructors_converters);
		KM_TEST_REQUIRED(constructor.get_object_cv_type() == cvr_type_constructors_converters);
		KM_TEST_REQUIRED(constructor.get_return_type() == cvr_type_constructors_converters);
		KM_TEST_REQUIRED(constructor.get_formal_arguments_count() == 1);
		KM_TEST_REQUIRED(constructor.get_formal_argument(0).get_name() == "a"_sv);
		KM_TEST_REQUIRED(constructor.get_formal_argument(0).get_type() == query_cvr_type<int>());
		KM_TEST_REQUIRED(constructor.get_formal_argument(0).get_default_value().is_empty());
		KM_TEST_REQUIRED(constructor.get_formal_argument(1).get_name().empty());
		KM_TEST_REQUIRED(!constructor.get_formal_argument(1).get_type().is_valid());
		KM_TEST_REQUIRED(constructor.get_formal_argument(1).get_default_value().is_empty());

		// Try invoking the constructor.
		std::optional<object> const result = constructor.invoke(to_span(make_object_array_by_copy(20)));
		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result->get_cvr_type() == query_cvr_type<constructors_converters>());
		constructors_converters const* const result_value = static_cast<constructors_converters*>(result->get_raw_pointer());
		KM_TEST_REQUIRED(result_value->get_a() == 20);
		KM_TEST_REQUIRED(result_value->get_b() == 0.f);
	}

	{
		// constructors_converters(float)
		function const constructor = constructors[2];
		KM_TEST_REQUIRED(constructor.is_valid());
		KM_TEST_REQUIRED(constructor.get_name() == "constructor.float"_sv);
		KM_TEST_REQUIRED(constructor.is_invocable());
		KM_TEST_REQUIRED(!constructor.is_global());
		KM_TEST_REQUIRED(constructor.is_member());
		KM_TEST_REQUIRED(constructor.is_static_member());
		KM_TEST_REQUIRED(!constructor.is_const());
		KM_TEST_REQUIRED(constructor.get_object_type() == type_constructors_converters);
		KM_TEST_REQUIRED(constructor.get_object_cv_type() == cvr_type_constructors_converters);
		KM_TEST_REQUIRED(constructor.get_return_type() == cvr_type_constructors_converters);
		KM_TEST_REQUIRED(constructor.get_formal_arguments_count() == 1);
		KM_TEST_REQUIRED(constructor.get_formal_argument(0).get_name() == "b"_sv);
		KM_TEST_REQUIRED(constructor.get_formal_argument(0).get_type() == query_cvr_type<float>());
		KM_TEST_REQUIRED(constructor.get_formal_argument(0).get_default_value().is_empty());
		KM_TEST_REQUIRED(constructor.get_formal_argument(1).get_name().empty());
		KM_TEST_REQUIRED(!constructor.get_formal_argument(1).get_type().is_valid());
		KM_TEST_REQUIRED(constructor.get_formal_argument(1).get_default_value().is_empty());

		// Try invoking the constructor.
		std::optional<object> const result = constructor.invoke(to_span(make_object_array_by_copy(3.f)));
		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result->get_cvr_type() == query_cvr_type<constructors_converters>());
		constructors_converters const* const result_value = static_cast<constructors_converters*>(result->get_raw_pointer());
		KM_TEST_REQUIRED(result_value->get_a() == 0);
		KM_TEST_REQUIRED(result_value->get_b() == 3.f);
	}

	{
		// static constructors_converters static_constructor(float)
		function const constructor = constructors[3];
		KM_TEST_REQUIRED(constructor.is_valid());
		KM_TEST_REQUIRED(constructor.get_name() == "static_constructor"_sv);
		KM_TEST_REQUIRED(constructor.is_invocable());
		KM_TEST_REQUIRED(!constructor.is_global());
		KM_TEST_REQUIRED(constructor.is_member());
		KM_TEST_REQUIRED(constructor.is_static_member());
		KM_TEST_REQUIRED(!constructor.is_const());
		KM_TEST_REQUIRED(constructor.get_object_type() == type_constructors_converters);
		KM_TEST_REQUIRED(constructor.get_object_cv_type() == cvr_type_constructors_converters);
		KM_TEST_REQUIRED(constructor.get_return_type() == cvr_type_constructors_converters);
		KM_TEST_REQUIRED(constructor.get_formal_arguments_count() == 1);
		KM_TEST_REQUIRED(constructor.get_formal_argument(0).get_name() == "b"_sv);
		KM_TEST_REQUIRED(constructor.get_formal_argument(0).get_type() == query_cvr_type<float>());
		KM_TEST_REQUIRED(constructor.get_formal_argument(0).get_default_value().is_empty());
		KM_TEST_REQUIRED(constructor.get_formal_argument(1).get_name().empty());
		KM_TEST_REQUIRED(!constructor.get_formal_argument(1).get_type().is_valid());
		KM_TEST_REQUIRED(constructor.get_formal_argument(1).get_default_value().is_empty());

		// Try invoking the constructor.
		std::optional<object> const result = constructor.invoke(to_span(make_object_array_by_copy(88.f)));
		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result->get_cvr_type() == query_cvr_type<constructors_converters>());
		constructors_converters const* const result_value = static_cast<constructors_converters*>(result->get_raw_pointer());
		KM_TEST_REQUIRED(result_value->get_a() == 0);
		KM_TEST_REQUIRED(result_value->get_b() == 44.f);
	}

	{
		// static constructors_converters static_converting_constructor(float)
		function const constructor = constructors[4];
		KM_TEST_REQUIRED(constructor.is_valid());
		KM_TEST_REQUIRED(constructor.get_name() == "static_converting_constructor"_sv);
		KM_TEST_REQUIRED(constructor.is_invocable());
		KM_TEST_REQUIRED(!constructor.is_global());
		KM_TEST_REQUIRED(constructor.is_member());
		KM_TEST_REQUIRED(constructor.is_static_member());
		KM_TEST_REQUIRED(!constructor.is_const());
		KM_TEST_REQUIRED(constructor.get_object_type() == type_constructors_converters);
		KM_TEST_REQUIRED(constructor.get_object_cv_type() == cvr_type_constructors_converters);
		KM_TEST_REQUIRED(constructor.get_return_type() == cvr_type_constructors_converters);
		KM_TEST_REQUIRED(constructor.get_formal_arguments_count() == 1);
		KM_TEST_REQUIRED(constructor.get_formal_argument(0).get_name() == "b"_sv);
		KM_TEST_REQUIRED(constructor.get_formal_argument(0).get_type() == query_cvr_type<float>());
		KM_TEST_REQUIRED(constructor.get_formal_argument(0).get_default_value().is_empty());
		KM_TEST_REQUIRED(constructor.get_formal_argument(1).get_name().empty());
		KM_TEST_REQUIRED(!constructor.get_formal_argument(1).get_type().is_valid());
		KM_TEST_REQUIRED(constructor.get_formal_argument(1).get_default_value().is_empty());

		// Try invoking the constructor.
		std::optional<object> const result = constructor.invoke(to_span(make_object_array_by_copy(15.f)));
		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result->get_cvr_type() == query_cvr_type<constructors_converters>());
		constructors_converters const* const result_value = static_cast<constructors_converters*>(result->get_raw_pointer());
		KM_TEST_REQUIRED(result_value->get_a() == 0);
		KM_TEST_REQUIRED(result_value->get_b() == 30.f);
	}
}

// Test that reflected constructor functions can be retrieved by signature using the find_constructor() method.
KM_TEST("km/rtti/type/find_constructor")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	type const type_constructors_converters = query_type<constructors_converters>();
	std::vector<function> const constructors = type_constructors_converters.get_constructors();
	KM_TEST_REQUIRED(constructors.size() == 5);

	{
		// constructors_converters(int, float) is the first constructor function.
		function const constructor = type_constructors_converters.find_constructor(to_span(make_cvr_type_array<int, float>()));
		KM_TEST_REQUIRED(constructor == constructors[0]);
	}

	{
		// constructors_converters(int) is the second constructor function.
		function const constructor = type_constructors_converters.find_constructor(to_span(make_cvr_type_array<int>()));
		KM_TEST_REQUIRED(constructor == constructors[1]);
	}

	{
		// constructors_converters(float) is the third constructor function.
		// static TestConstructors static_constructor(float) is the fourth constructor function;
		// however, it's hidden by the previous one because it has the same signature.
		// static TestConstructors static_converting_constructor(float) is the fifth constructor function;
		// however, it's hidden for the same reason.
		function const constructor = type_constructors_converters.find_constructor(to_span(make_cvr_type_array<float>()));
		KM_TEST_REQUIRED(constructor == constructors[2]);
	}

	{
		// There's no constructor accepting float then int.
		function const constructor = type_constructors_converters.find_constructor(to_span(make_cvr_type_array<float, int>()));
		KM_TEST_REQUIRED(!constructor.is_valid());
	}
}

// Test that reflected constructor functions can be retrieved by signature using the find_constructors() method.
KM_TEST("km/rtti/type/find_constructors")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	type const type_constructors_converters = query_type<constructors_converters>();
	std::vector<function> const constructors = type_constructors_converters.get_constructors();
	KM_TEST_REQUIRED(constructors.size() == 5);

	{
		// constructors_converters(int, float) is the first constructor function.
		std::vector<function> const result = type_constructors_converters.find_constructors(to_span(make_cvr_type_array<int, float>()));
		KM_TEST_REQUIRED(are_spans_equal(to_const_span(result), to_const_span(std::array<function, 1>{
			constructors[0]
		})));
	}

	{
		// constructors_converters(int) is the second constructor function.
		std::vector<function> const result = type_constructors_converters.find_constructors(to_span(make_cvr_type_array<int>()));
		KM_TEST_REQUIRED(are_spans_equal(to_const_span(result), to_const_span(std::array<function, 1>{
			constructors[1]
		})));
	}

	{
		// constructors_converters(float) is the third constructor function.
		// static constructors_converters static_constructor(float) is the fourth constructor function.
		// static TestConstructors static_converting_constructor(float) is the fifth constructor function.
		std::vector<function> const result = type_constructors_converters.find_constructors(to_span(make_cvr_type_array<float>()));
		KM_TEST_REQUIRED(are_spans_equal(to_const_span(result), to_const_span(std::array<function, 3>{
			constructors[2],
			constructors[3],
			constructors[4]
		})));
	}

	{
		// There's no constructor accepting float and int in this order.
		std::vector<function> const result = type_constructors_converters.find_constructors(to_span(make_cvr_type_array<float, int>()));
		KM_TEST_REQUIRED(result.empty());
	}
}

// Test that converting constructor functions are reflected correctly and can be retrieved with get_converting_constructors().
KM_TEST("km/rtti/type/converting_constructors")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	type const type_constructors_converters = query_type<constructors_converters>();
	cvr_type const cvr_type_constructors_converters = query_cvr_type<constructors_converters>();
	std::vector<function> const constructors = type_constructors_converters.get_converting_constructors();
	KM_TEST_REQUIRED(constructors.size() == 2);

	{
		// constructors_converters(float)
		function const constructor = constructors[0];
		KM_TEST_REQUIRED(constructor.is_valid());
		KM_TEST_REQUIRED(constructor.get_name() == "constructor.float"_sv);
		KM_TEST_REQUIRED(constructor.is_invocable());
		KM_TEST_REQUIRED(!constructor.is_global());
		KM_TEST_REQUIRED(constructor.is_member());
		KM_TEST_REQUIRED(constructor.is_static_member());
		KM_TEST_REQUIRED(!constructor.is_const());
		KM_TEST_REQUIRED(constructor.get_object_type() == type_constructors_converters);
		KM_TEST_REQUIRED(constructor.get_object_cv_type() == cvr_type_constructors_converters);
		KM_TEST_REQUIRED(constructor.get_return_type() == cvr_type_constructors_converters);
		KM_TEST_REQUIRED(constructor.get_formal_arguments_count() == 1);
		KM_TEST_REQUIRED(constructor.get_formal_argument(0).get_name() == "b"_sv);
		KM_TEST_REQUIRED(constructor.get_formal_argument(0).get_type() == query_cvr_type<float>());
		KM_TEST_REQUIRED(constructor.get_formal_argument(0).get_default_value().is_empty());
		KM_TEST_REQUIRED(constructor.get_formal_argument(1).get_name().empty());
		KM_TEST_REQUIRED(!constructor.get_formal_argument(1).get_type().is_valid());
		KM_TEST_REQUIRED(constructor.get_formal_argument(1).get_default_value().is_empty());

		// Try invoking the constructor.
		std::optional<object> const result = constructor.invoke(to_span(make_object_array_by_copy(9.f)));
		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result->get_cvr_type() == query_cvr_type<constructors_converters>());
		constructors_converters const* const result_value = static_cast<constructors_converters*>(result->get_raw_pointer());
		KM_TEST_REQUIRED(result_value->get_a() == 0);
		KM_TEST_REQUIRED(result_value->get_b() == 9.f);
	}

	{
		// static constructors_converters static_converting_constructor(float)
		function const constructor = constructors[1];
		KM_TEST_REQUIRED(constructor.is_valid());
		KM_TEST_REQUIRED(constructor.get_name() == "static_converting_constructor"_sv);
		KM_TEST_REQUIRED(constructor.is_invocable());
		KM_TEST_REQUIRED(!constructor.is_global());
		KM_TEST_REQUIRED(constructor.is_member());
		KM_TEST_REQUIRED(constructor.is_static_member());
		KM_TEST_REQUIRED(!constructor.is_const());
		KM_TEST_REQUIRED(constructor.get_object_type() == type_constructors_converters);
		KM_TEST_REQUIRED(constructor.get_object_cv_type() == cvr_type_constructors_converters);
		KM_TEST_REQUIRED(constructor.get_return_type() == cvr_type_constructors_converters);
		KM_TEST_REQUIRED(constructor.get_formal_arguments_count() == 1);
		KM_TEST_REQUIRED(constructor.get_formal_argument(0).get_name() == "b"_sv);
		KM_TEST_REQUIRED(constructor.get_formal_argument(0).get_type() == query_cvr_type<float>());
		KM_TEST_REQUIRED(constructor.get_formal_argument(0).get_default_value().is_empty());
		KM_TEST_REQUIRED(constructor.get_formal_argument(1).get_name().empty());
		KM_TEST_REQUIRED(!constructor.get_formal_argument(1).get_type().is_valid());
		KM_TEST_REQUIRED(constructor.get_formal_argument(1).get_default_value().is_empty());

		// Try invoking the constructor.
		std::optional<object> const result = constructor.invoke(to_span(make_object_array_by_copy(2.f)));
		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result->get_cvr_type() == query_cvr_type<constructors_converters>());
		constructors_converters const* const result_value = static_cast<constructors_converters*>(result->get_raw_pointer());
		KM_TEST_REQUIRED(result_value->get_a() == 0);
		KM_TEST_REQUIRED(result_value->get_b() == 4.f);
	}
}

// Test that reflected converting constructor functions can be retrieved by signature using the find_converting_constructor() method.
KM_TEST("km/rtti/type/find_converting_constructor")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	type const type_constructors_converters = query_type<constructors_converters>();
	std::vector<function> const constructors = type_constructors_converters.get_converting_constructors();
	KM_TEST_REQUIRED(constructors.size() == 2);

	{
		// constructors_converters(float) is the first converting constructor function.
		// static TestConstructors static_converting_constructor(float) is the second converting constructor function;
		// however, it's hidden by the first one.
		function const constructor = type_constructors_converters.find_converting_constructor(query_type<float>());
		KM_TEST_REQUIRED(constructor == constructors[0]);
	}

	{
		// There's no converting constructor accepting int, although there's a (non-converting) constructor that does.
		function const constructor = type_constructors_converters.find_converting_constructor(query_type<int>());
		KM_TEST_REQUIRED(!constructor.is_valid());
	}
}

// Test that reflected converting constructor functions can be retrieved by signature using the find_converting_constructors() method.
KM_TEST("km/rtti/type/find_converting_constructors")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	type const type_constructors_converters = query_type<constructors_converters>();
	std::vector<function> const constructors = type_constructors_converters.get_converting_constructors();
	KM_TEST_REQUIRED(constructors.size() == 2);

	{
		// constructors_converters(float) is the first converting constructor function.
		// static TestConstructors static_converting_constructor(float) is the second converting constructor function.
		auto const signature = make_cvr_type_array<float>();
		std::vector<function> const result = type_constructors_converters.find_converting_constructors(query_type<float>());
		KM_TEST_REQUIRED(are_spans_equal(to_const_span(result), to_const_span(std::array<function, 2>{
			constructors[0],
			constructors[1]
		})));
	}

	{
		// There's no converting constructor accepting int, although there's a (non-converting) constructor that does.
		std::vector<function> const result = type_constructors_converters.find_converting_constructors(query_type<int>());
		KM_TEST_REQUIRED(result.empty());
	}
}

// Test that conversion operator functions are reflected correctly and can be retrieved with get_conversion_operators().
KM_TEST("km/rtti/type/conversion_operators")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	type const type_constructors_converters = query_type<constructors_converters>();
	cvr_type const cvr_type_constructors_converters = query_cvr_type<constructors_converters const>();
	std::vector<function> const converters = type_constructors_converters.get_conversion_operators();
	KM_TEST_REQUIRED(converters.size() == 2);

	object const this_object = object::make(copy_initialization, constructors_converters{ 1, 3.f });

	{
		// operator bool() const
		function const converter = converters[0];
		KM_TEST_REQUIRED(converter.is_valid());
		KM_TEST_REQUIRED(converter.get_name() == "operator bool"_sv);
		KM_TEST_REQUIRED(converter.is_invocable());
		KM_TEST_REQUIRED(!converter.is_global());
		KM_TEST_REQUIRED(converter.is_member());
		KM_TEST_REQUIRED(!converter.is_static_member());
		KM_TEST_REQUIRED(converter.is_const());
		KM_TEST_REQUIRED(converter.get_object_type() == type_constructors_converters);
		KM_TEST_REQUIRED(converter.get_object_cv_type() == cvr_type_constructors_converters);
		KM_TEST_REQUIRED(converter.get_return_type() == query_cvr_type<bool>());
		KM_TEST_REQUIRED(converter.get_formal_arguments_count() == 0);
		KM_TEST_REQUIRED(converter.get_formal_argument(0).get_name().empty());
		KM_TEST_REQUIRED(!converter.get_formal_argument(0).get_type().is_valid());
		KM_TEST_REQUIRED(converter.get_formal_argument(0).get_default_value().is_empty());

		// Try invoking the conversion operator.
		std::optional<object> const result = converter.invoke(this_object, {});
		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result->get_cvr_type() == query_cvr_type<bool>());
		KM_TEST_REQUIRED(*static_cast<bool*>(result->get_raw_pointer()) == true);
	}

	{
		// static bool external_bool_converter(constructors_converters const&)
		function const converter = converters[1];
		KM_TEST_REQUIRED(converter.is_valid());
		KM_TEST_REQUIRED(converter.get_name() == "external_bool_converter"_sv);
		KM_TEST_REQUIRED(converter.is_invocable());
		KM_TEST_REQUIRED(!converter.is_global());
		KM_TEST_REQUIRED(converter.is_member());
		KM_TEST_REQUIRED(!converter.is_static_member());
		KM_TEST_REQUIRED(converter.is_const());
		KM_TEST_REQUIRED(converter.get_object_type() == type_constructors_converters);
		KM_TEST_REQUIRED(converter.get_object_cv_type() == cvr_type_constructors_converters);
		KM_TEST_REQUIRED(converter.get_return_type() == query_cvr_type<bool>());
		KM_TEST_REQUIRED(converter.get_formal_arguments_count() == 0);
		KM_TEST_REQUIRED(converter.get_formal_argument(0).get_name().empty());
		KM_TEST_REQUIRED(!converter.get_formal_argument(0).get_type().is_valid());
		KM_TEST_REQUIRED(converter.get_formal_argument(0).get_default_value().is_empty());

		// Try invoking the conversion operator.
		std::optional<object> const result = converter.invoke(this_object, {});
		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result->get_cvr_type() == query_cvr_type<bool>());
		KM_TEST_REQUIRED(*static_cast<bool*>(result->get_raw_pointer()) == false);
	}
}

// Test that reflected conversion operator functions can be retrieved by signature using the find_conversion_operator() method.
KM_TEST("km/rtti/type/find_conversion_operator")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	type const type_constructors_converters = query_type<constructors_converters>();
	std::vector<function> const converters = type_constructors_converters.get_conversion_operators();
	KM_TEST_REQUIRED(converters.size() == 2);

	{
		// operator bool() const is the first conversion operator function.
		// static bool external_bool_converter(constructors_converters const&) is the second conversion operator function;
		// however, it's hidden by the first one.
		function const converter = type_constructors_converters.find_conversion_operator(query_type<bool>());
		KM_TEST_REQUIRED(converter == converters[0]);
	}

	{
		// There's no conversion operator to float.
		function const constructor = type_constructors_converters.find_conversion_operator(query_type<float>());
		KM_TEST_REQUIRED(!constructor.is_valid());
	}
}

// Test that reflected conversion operator functions can be retrieved by signature using the find_conversion_operators() method.
KM_TEST("km/rtti/type/find_conversion_operators")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	type const type_constructors_converters = query_type<constructors_converters>();
	std::vector<function> const converters = type_constructors_converters.get_conversion_operators();
	KM_TEST_REQUIRED(converters.size() == 2);

	{
		// operator bool() const is the first conversion operator function.
		// static bool external_bool_converter(constructors_converters const&) is the second conversion operator function.
		std::vector<function> const result = type_constructors_converters.find_conversion_operators(query_type<bool>());
		KM_TEST_REQUIRED(are_spans_equal(to_const_span(result), to_const_span(std::array<function, 2>{
			converters[0],
			converters[1]
		})));
	}

	{
		// There's no conversion operator to float.
		std::vector<function> const result = type_constructors_converters.find_conversion_operators(query_type<float>());
		KM_TEST_REQUIRED(result.empty());
	}
}

//! @brief Enum type with enumerators used in RTTI unit tests.
enum class enum_with_enumerators : int16_t
{
	test_value_a = 0,
	test_value_b,
	test_value_c = 42,
	another_value,
	unregistered_value = 127
};

KM_RTTI_EXTEND_CPP_TYPE(enum_with_enumerators, t_extender)
{
	t_extender.add_data<default_data::label>("Enum with Enumerators");
	t_extender.add_data<default_data::description>("Enum type with enumerators used in RTTI unit tests.");
	t_extender.add_enumerators({ {
		{ enum_with_enumerators::test_value_a, "test_value_a"_sv },
		{ enum_with_enumerators::test_value_b, "test_value_b"_sv },
		{ enum_with_enumerators::test_value_c, "test_value_c"_sv },
		{ enum_with_enumerators::another_value, "another_value"_sv }
	} });
}

template<typename T>
bool check_enumerator_value(type t_type, size_t t_enumerator_index, T t_expected_value)
{
	object const enumerator = t_type.get_enumerator_value(t_enumerator_index);
	if (enumerator.get_type() != query_type<T>())
	{
		return false;
	}

	auto const enumerator_value = static_cast<T const*>(enumerator.get_raw_const_pointer());
	return (enumerator_value && (*enumerator_value == t_expected_value));
}

// Test that it's possible to add enumerators to an enum type T and that the info about them (values and names) can be retrieved correctly.
KM_TEST("km/rtti/type/enumerators")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	type const type_enum_with_enumerators = query_type<enum_with_enumerators>();
	KM_TEST_REQUIRED(type_enum_with_enumerators.is_enum());
	KM_TEST_REQUIRED(type_enum_with_enumerators.get_enumerators_count() == 4);
	KM_TEST_REQUIRED(check_enumerator_value(type_enum_with_enumerators, 0, enum_with_enumerators::test_value_a));
	KM_TEST_REQUIRED(check_enumerator_value(type_enum_with_enumerators, 1, enum_with_enumerators::test_value_b));
	KM_TEST_REQUIRED(check_enumerator_value(type_enum_with_enumerators, 2, enum_with_enumerators::test_value_c));
	KM_TEST_REQUIRED(check_enumerator_value(type_enum_with_enumerators, 3, enum_with_enumerators::another_value));
	KM_TEST_REQUIRED(type_enum_with_enumerators.get_enumerator_name(0) == "test_value_a"_sv);
	KM_TEST_REQUIRED(type_enum_with_enumerators.get_enumerator_name(1) == "test_value_b"_sv);
	KM_TEST_REQUIRED(type_enum_with_enumerators.get_enumerator_name(2) == "test_value_c"_sv);
	KM_TEST_REQUIRED(type_enum_with_enumerators.get_enumerator_name(3) == "another_value"_sv);
}

//! @brief Test function used in RTTI unit tests for pointer types.
static bool function_pointer_test(int)
{
	return false;
}

// Test that dereferenceable pointer types can be dereferenced using the type::dereference() API family.
KM_TEST("km/rtti/type/dereference")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	{
		// Pointer to non-const.
		type const type_int_pointer = query_type<int*>();
		KM_TEST_REQUIRED(type_int_pointer.is_pointer());
		KM_TEST_REQUIRED(type_int_pointer.can_be_dereferenced());
		KM_TEST_REQUIRED(!type_int_pointer.get_pointee_type().is_const());
		KM_TEST_REQUIRED(!type_int_pointer.get_pointee_type().is_volatile());

		int value{};
		int* const value_pointer = &value;

		void* const result = type_int_pointer.dereference(&value_pointer);
		KM_TEST_REQUIRED(result == &value);

		void const* const result_const = type_int_pointer.dereference_const(&value_pointer);
		KM_TEST_REQUIRED(result_const == &value);
	}

	{
		// Pointer to const.
		type const type_float_const_pointer = query_type<float const*>();
		KM_TEST_REQUIRED(type_float_const_pointer.is_pointer());
		KM_TEST_REQUIRED(type_float_const_pointer.can_be_dereferenced());
		KM_TEST_REQUIRED(type_float_const_pointer.get_pointee_type().is_const());
		KM_TEST_REQUIRED(!type_float_const_pointer.get_pointee_type().is_volatile());

		float const value{};
		float const* const value_pointer = &value;

		// Pointer to const cannot be dereferenced with dereference().
		void* const result = type_float_const_pointer.dereference(&value_pointer);
		KM_TEST_REQUIRED(result == nullptr);

		void const* const result_const = type_float_const_pointer.dereference_const(&value_pointer);
		KM_TEST_REQUIRED(result_const == &value);
	}

	{
		// Pointers to function cannot be dereferenced.
		type const type_function_pointer_bool_int = query_type<bool(*)(int)>();
		KM_TEST_REQUIRED(type_function_pointer_bool_int.is_pointer());
		KM_TEST_REQUIRED(!type_function_pointer_bool_int.can_be_dereferenced());

		bool(* const value_pointer)(int) = std::addressof(function_pointer_test);

		void* const result = type_function_pointer_bool_int.dereference(&value_pointer);
		KM_TEST_REQUIRED(result == nullptr);

		void const* const result_const = type_function_pointer_bool_int.dereference_const(&value_pointer);
		KM_TEST_REQUIRED(result_const == nullptr);
	}

	{
		// void* cannot be dereferenced.
		type const type_void_pointer = query_type<void*>();
		KM_TEST_REQUIRED(type_void_pointer.is_pointer());
		KM_TEST_REQUIRED(!type_void_pointer.can_be_dereferenced());

		// We need a non-nullptr value_pointer so that we can verify that it cannot be dereferenced.
		int value{};
		void* const value_pointer = &value;

		void* const result = type_void_pointer.dereference(&value_pointer);
		KM_TEST_REQUIRED(result == nullptr);

		void const* const result_const = type_void_pointer.dereference_const(&value_pointer);
		KM_TEST_REQUIRED(result_const == nullptr);
	}

	{
		// Dereferencing a nullptr will give nullptr.
		type const type_int_pointer = query_type<int*>();
		KM_TEST_REQUIRED(type_int_pointer.is_pointer());
		KM_TEST_REQUIRED(type_int_pointer.can_be_dereferenced());
		KM_TEST_REQUIRED(!type_int_pointer.get_pointee_type().is_const());
		KM_TEST_REQUIRED(!type_int_pointer.get_pointee_type().is_volatile());

		int* const value_pointer = nullptr;

		void* const result = type_int_pointer.dereference(&value_pointer);
		KM_TEST_REQUIRED(result == nullptr);

		void const* const result_const = type_int_pointer.dereference_const(&value_pointer);
		KM_TEST_REQUIRED(result_const == nullptr);
	}

}

// @todo More cvr_type tests.

KM_TYPED_TEST(km_rtti_cvr_type_native_types_properties, "km/rtti/cvr_type/native_types_properties", Type)
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	cvr_type const test_type = query_cvr_type<Type>();

	KM_TEST_REQUIRED(test_type.is_valid());
	KM_TEST_REQUIRED(test_type.get_unqualified_type() == query_type<std::remove_cv_t<std::remove_reference_t<Type>>>());
	KM_TEST_REQUIRED(test_type.is_const() == std::is_const_v<std::remove_reference_t<Type>>);
	KM_TEST_REQUIRED(test_type.is_volatile() == std::is_volatile_v<std::remove_reference_t<Type>>);
	KM_TEST_REQUIRED(test_type.is_reference() == std::is_reference_v<Type>);
	KM_TEST_REQUIRED(test_type.is_lvalue_reference() == std::is_lvalue_reference_v<Type>);
	KM_TEST_REQUIRED(test_type.is_rvalue_reference() == std::is_rvalue_reference_v<Type>);
}
KM_TYPED_TEST_INSTANCE(km_rtti_cvr_type_native_types_properties, void)
// Test every possible combination of cvr qualifiers.
KM_TYPED_TEST_INSTANCE(km_rtti_cvr_type_native_types_properties, float)
KM_TYPED_TEST_INSTANCE(km_rtti_cvr_type_native_types_properties, const float)
KM_TYPED_TEST_INSTANCE(km_rtti_cvr_type_native_types_properties, volatile float)
KM_TYPED_TEST_INSTANCE(km_rtti_cvr_type_native_types_properties, const volatile float)
KM_TYPED_TEST_INSTANCE(km_rtti_cvr_type_native_types_properties, float&)
KM_TYPED_TEST_INSTANCE(km_rtti_cvr_type_native_types_properties, const float&)
KM_TYPED_TEST_INSTANCE(km_rtti_cvr_type_native_types_properties, volatile float&)
KM_TYPED_TEST_INSTANCE(km_rtti_cvr_type_native_types_properties, const volatile float&)
KM_TYPED_TEST_INSTANCE(km_rtti_cvr_type_native_types_properties, float&&)
KM_TYPED_TEST_INSTANCE(km_rtti_cvr_type_native_types_properties, const float&&)
KM_TYPED_TEST_INSTANCE(km_rtti_cvr_type_native_types_properties, volatile float&&)
KM_TYPED_TEST_INSTANCE(km_rtti_cvr_type_native_types_properties, const volatile float&&)

}
