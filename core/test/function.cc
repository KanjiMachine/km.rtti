//!
//! \file   function.cc
//! \author KanjiMachine
//! \brief  Unit tests for km::rtti::function.
//!

// C++
#include <memory>
#include <type_traits>
#if KM_RTTI_UNIT_TESTS_WITH_EXTERNAL_LIBRARY
#include <cmath>
#endif

// km.common
#include <km/traits.h>

// km.test
#include <km/test/framework.h>

// km.rtti
#include <km/rtti/default_data.h>
#include <km/rtti/extension_framework.h>
#include <km/rtti/formal_argument.h>
#include <km/rtti/function.h>
#include <km/rtti/object.h>
#include <km/rtti/system.h>
#include <km/rtti/type.h>

#if KM_RTTI_UNIT_TESTS_WITH_EXTERNAL_LIBRARY
// km.rtti unit tests external helper library
#include <external_library.h>
#endif

#include "utils/common.h"

namespace km::rtti::test
{

// Test the is_valid() and invalid() methods of function.
KM_TEST("km/rtti/function/invalid")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	function const invalid_function;
	function const invalid_function_2 = function::invalid();
	KM_TEST_REQUIRED(!invalid_function.is_valid());
	KM_TEST_REQUIRED(!invalid_function_2.is_valid());
	KM_TEST_REQUIRED(invalid_function == invalid_function_2);
}

//! \brief Flag used to detect whether global_routine() has been invoked or not.
static bool global_routine_invoked = false;

//! \brief Test global function with void return type and parameters with different types and cvr qualifiers.
void global_routine(int /*t_my_int_param*/, float& /*t_my_float_reference_param*/, char const& /*t_my_char_const_reference_param*/) noexcept
{
	global_routine_invoked = true;
}

//! \brief Test global function (without side effects) with a default value parameter and that returns by value.
//! \note The use of constexpr should not make any difference.
constexpr int global_function_return_by_value(int t_a, int t_b = 3)
{
	return (2 * t_a) + (4 * t_a * t_b);
}

//! \brief Test global function without parameters that returns by reference.
//! \note The use of static should not make any difference.
static bool& global_function_return_by_reference()
{
	static bool value = true;
	return value;
}

KM_RTTI_EXTEND_CPP_FUNCTION(global_routine, t_extender)
{
	t_extender.add_data<default_data::label>("Global routine");
	t_extender.add_data<default_data::description>("Global routine for RTTI unit tests.");

	if (auto argument_extender = t_extender.get_next_formal_argument("t_my_int_param"_sv))
	{
		argument_extender.add_data<default_data::label>("My int parameter");
	}

	if (auto argument_extender = t_extender.get_next_formal_argument("t_my_float_reference_param"_sv))
	{
		argument_extender.add_data<default_data::label>("My float reference parameter");
	}

	if (auto argument_extender = t_extender.get_next_formal_argument("t_my_char_const_reference_param"_sv))
	{
		argument_extender.add_data<default_data::label>("My char const reference parameter");
	}
}

KM_RTTI_EXTEND_CPP_FUNCTION(global_function_return_by_value, t_extender)
{
	t_extender.add_data<default_data::label>("Global function returning by value");
	t_extender.add_data<default_data::description>("Global function for RTTI unit tests.");

	if (auto argument_extender = t_extender.get_next_formal_argument("t_a"_sv))
	{
		argument_extender.add_data<default_data::label>("First value");
	}

	if (auto argument_extender = t_extender.get_next_formal_argument("t_b"_sv))
	{
		argument_extender.add_data<default_data::label>("Second value");
		argument_extender.set_default_value(std::in_place_type<int>, 3);
	}
}

KM_RTTI_EXTEND_CPP_FUNCTION(global_function_return_by_reference, t_extender)
{
	t_extender.add_data<default_data::label>("Global function returning by reference");
	t_extender.add_data<default_data::description>("Global function for RTTI unit tests.");
}

// Test that reflected global functions can be accessed correctly.
KM_TEST("km/rtti/function/global")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	// Global method.
	function const function_global_routine = query_function<std::addressof(global_routine)>();
	KM_TEST_REQUIRED(function_global_routine.is_valid());
	// The name of a global function is implementation-defined.
	KM_TEST_REQUIRED(function_global_routine.is_global());
	KM_TEST_REQUIRED(function_global_routine.is_invocable());
	KM_TEST_REQUIRED(!function_global_routine.is_member());
	KM_TEST_REQUIRED(!function_global_routine.is_static_member());
	KM_TEST_REQUIRED(!function_global_routine.is_const());
	KM_TEST_REQUIRED(!function_global_routine.get_object_type().is_valid());
	KM_TEST_REQUIRED(!function_global_routine.get_object_cv_type().is_valid());
	KM_TEST_REQUIRED(function_global_routine.get_return_type() == query_cvr_type<void>());
	KM_TEST_REQUIRED(function_global_routine.get_formal_arguments_count() == 3);
	KM_TEST_REQUIRED(function_global_routine.get_formal_argument(0).get_name() == "t_my_int_param"_sv);
	KM_TEST_REQUIRED(function_global_routine.get_formal_argument(0).get_type() == query_cvr_type<int>());
	KM_TEST_REQUIRED(function_global_routine.get_formal_argument(0).get_default_value().is_empty());
	KM_TEST_REQUIRED(function_global_routine.get_formal_argument(1).get_name() == "t_my_float_reference_param"_sv);
	KM_TEST_REQUIRED(function_global_routine.get_formal_argument(1).get_type() == query_cvr_type<float&>());
	KM_TEST_REQUIRED(function_global_routine.get_formal_argument(1).get_default_value().is_empty());
	KM_TEST_REQUIRED(function_global_routine.get_formal_argument(2).get_name() == "t_my_char_const_reference_param"_sv);
	KM_TEST_REQUIRED(function_global_routine.get_formal_argument(2).get_type() == query_cvr_type<char const&>());
	KM_TEST_REQUIRED(function_global_routine.get_formal_argument(2).get_default_value().is_empty());
	KM_TEST_REQUIRED(function_global_routine.get_formal_argument(3).get_name().empty());
	KM_TEST_REQUIRED(!function_global_routine.get_formal_argument(3).get_type().is_valid());
	KM_TEST_REQUIRED(function_global_routine.get_formal_argument(3).get_default_value().is_empty());

	// Global function returning by value.
	function const function_global_function_return_by_value = query_function<std::addressof(global_function_return_by_value)>();
	KM_TEST_REQUIRED(function_global_function_return_by_value.is_valid());
	// The name of a global function is implementation-defined.
	KM_TEST_REQUIRED(function_global_function_return_by_value.is_global());
	KM_TEST_REQUIRED(function_global_function_return_by_value.is_invocable());
	KM_TEST_REQUIRED(!function_global_function_return_by_value.is_member());
	KM_TEST_REQUIRED(!function_global_function_return_by_value.is_static_member());
	KM_TEST_REQUIRED(!function_global_function_return_by_value.is_const());
	KM_TEST_REQUIRED(!function_global_function_return_by_value.get_object_type().is_valid());
	KM_TEST_REQUIRED(!function_global_function_return_by_value.get_object_cv_type().is_valid());
	KM_TEST_REQUIRED(function_global_function_return_by_value.get_return_type() == query_type<int>());
	KM_TEST_REQUIRED(function_global_function_return_by_value.get_formal_arguments_count() == 2);
	KM_TEST_REQUIRED(function_global_function_return_by_value.get_formal_argument(0).get_name() == "t_a"_sv);
	KM_TEST_REQUIRED(function_global_function_return_by_value.get_formal_argument(0).get_type() == query_cvr_type<int>());
	KM_TEST_REQUIRED(function_global_function_return_by_value.get_formal_argument(0).get_default_value().is_empty());
	KM_TEST_REQUIRED(function_global_function_return_by_value.get_formal_argument(1).get_name() == "t_b"_sv);
	KM_TEST_REQUIRED(function_global_function_return_by_value.get_formal_argument(1).get_type() == query_cvr_type<int>());
	KM_TEST_REQUIRED(function_global_function_return_by_value.get_formal_argument(1).get_default_value().get_cvr_type() == query_cvr_type<int const&>());
	KM_TEST_REQUIRED(*static_cast<int const*>(function_global_function_return_by_value.get_formal_argument(1).get_default_value().get_raw_const_pointer()) == 3);
	KM_TEST_REQUIRED(function_global_function_return_by_value.get_formal_argument(2).get_name().empty());
	KM_TEST_REQUIRED(!function_global_function_return_by_value.get_formal_argument(2).get_type().is_valid());
	KM_TEST_REQUIRED(function_global_function_return_by_value.get_formal_argument(2).get_default_value().is_empty());

	// Global function returning by reference.
	function const function_global_function_return_by_reference = query_function<std::addressof(global_function_return_by_reference)>();
	KM_TEST_REQUIRED(function_global_function_return_by_reference.is_valid());
	// The name of a global function is implementation-defined.
	KM_TEST_REQUIRED(function_global_function_return_by_reference.is_global());
	KM_TEST_REQUIRED(function_global_function_return_by_reference.is_invocable());
	KM_TEST_REQUIRED(!function_global_function_return_by_reference.is_member());
	KM_TEST_REQUIRED(!function_global_function_return_by_reference.is_static_member());
	KM_TEST_REQUIRED(!function_global_function_return_by_reference.is_const());
	KM_TEST_REQUIRED(!function_global_function_return_by_reference.get_object_type().is_valid());
	KM_TEST_REQUIRED(!function_global_function_return_by_reference.get_object_cv_type().is_valid());
	KM_TEST_REQUIRED(function_global_function_return_by_reference.get_return_type() == query_cvr_type<bool&>());
	KM_TEST_REQUIRED(function_global_function_return_by_reference.get_formal_arguments_count() == 0);
	KM_TEST_REQUIRED(function_global_function_return_by_reference.get_formal_argument(0).get_name().empty());
	KM_TEST_REQUIRED(!function_global_function_return_by_reference.get_formal_argument(0).get_type().is_valid());
	KM_TEST_REQUIRED(function_global_function_return_by_reference.get_formal_argument(0).get_default_value().is_empty());

	// All the functions must be different.
	KM_TEST_REQUIRED(function_global_function_return_by_value != function_global_routine);
	KM_TEST_REQUIRED(function_global_function_return_by_reference != function_global_routine);
	KM_TEST_REQUIRED(function_global_function_return_by_reference != function_global_function_return_by_value);
}

//! \brief Struct type with member functions for RTTI unit tests.
struct member_functions
{
	int value = 33;

	//! \brief Reflected non-static non-const method with non-defaulted parameter.
	void set_value(int t_value)
	{
		value = t_value;
	}

	//! \brief Reflected non-static const function that returns by reference and has no parameters.
	const int& get_value() const
	{
		return value;
	}

	//! \brief Reflected static function that returns by value and has a parameter with a default value.
	static float random(bool t_even = false)
	{
		return t_even ? 42 : 3;
	}
};

KM_RTTI_EXTEND_CPP_TYPE(member_functions, t_extender)
{
	t_extender.add_data<default_data::label>("Member functions");
	t_extender.add_data<default_data::description>("Test struct used for RTTI function unit tests.");

	if (auto function_extender = t_extender.add_function<&member_functions::set_value>("set_value"_sv))
	{
		function_extender.add_data<default_data::label>("Set value");
		function_extender.add_data<default_data::description>("Reflected non-static non-const method with non-defaulted parameter.");

		if (auto argument_extender = function_extender.get_next_formal_argument("value"_sv))
		{
			argument_extender.add_data<default_data::label>("Value");
			argument_extender.add_data<default_data::description>("The new value.");
		}
	}

	if (auto function_extender = t_extender.add_function<&member_functions::get_value>("get_value"_sv))
	{
		function_extender.add_data<default_data::label>("Get value");
		function_extender.add_data<default_data::description>("Reflected non-static const function that returns by reference and has no parameters.");
	}

	if (auto function_extender = t_extender.add_static_function<&member_functions::random>("random"_sv))
	{
		function_extender.add_data<default_data::label>("Random");
		function_extender.add_data<default_data::description>("Reflected static function that returns by value and has a parameter with a default value.");

		if (auto argument_extender = function_extender.get_next_formal_argument("even"_sv))
		{
			argument_extender.add_data<default_data::label>("Even?");
			argument_extender.add_data<default_data::description>("Whether the random number should be even or not.");
			argument_extender.set_default_value(std::in_place_type<bool>, false);
		}
	}
}

// Test that member functions are reflected correctly.
KM_TEST("km/rtti/function/member")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	type const type_member_functions = query_type<member_functions>();
	KM_TEST_REQUIRED(type_member_functions.get_functions_count() == 3);

	// Non-static non-const member.
	function const function_set_value = type_member_functions.get_function(0);
	KM_TEST_REQUIRED(function_set_value.is_valid());
	KM_TEST_REQUIRED(function_set_value.get_name() == "set_value"_sv);
	KM_TEST_REQUIRED(function_set_value.is_invocable());
	KM_TEST_REQUIRED(!function_set_value.is_global());
	KM_TEST_REQUIRED(function_set_value.is_member());
	KM_TEST_REQUIRED(!function_set_value.is_static_member());
	KM_TEST_REQUIRED(!function_set_value.is_const());
	KM_TEST_REQUIRED(function_set_value.get_object_type() == query_type<member_functions>());
	KM_TEST_REQUIRED(function_set_value.get_object_cv_type() == query_cvr_type<member_functions>());
	KM_TEST_REQUIRED(function_set_value.get_return_type() == query_cvr_type<void>());
	KM_TEST_REQUIRED(function_set_value.get_formal_arguments_count() == 1);
	KM_TEST_REQUIRED(function_set_value.get_formal_argument(0).get_name() == "value"_sv);
	KM_TEST_REQUIRED(function_set_value.get_formal_argument(0).get_type() == query_cvr_type<int>());
	KM_TEST_REQUIRED(function_set_value.get_formal_argument(0).get_default_value().is_empty());
	KM_TEST_REQUIRED(function_set_value.get_formal_argument(1).get_name().empty());
	KM_TEST_REQUIRED(!function_set_value.get_formal_argument(1).get_type().is_valid());
	KM_TEST_REQUIRED(function_set_value.get_formal_argument(1).get_default_value().is_empty());

	// Non-static const member.
	function const function_get_value = type_member_functions.get_function(1);
	KM_TEST_REQUIRED(function_get_value.is_valid());
	KM_TEST_REQUIRED(function_get_value.get_name() == "get_value"_sv);
	KM_TEST_REQUIRED(function_get_value.is_invocable());
	KM_TEST_REQUIRED(!function_get_value.is_global());
	KM_TEST_REQUIRED(function_get_value.is_member());
	KM_TEST_REQUIRED(!function_get_value.is_static_member());
	KM_TEST_REQUIRED(function_get_value.is_const());
	KM_TEST_REQUIRED(function_get_value.get_object_type() == query_type<member_functions>());
	KM_TEST_REQUIRED(function_get_value.get_object_cv_type() == query_cvr_type<member_functions const>());
	KM_TEST_REQUIRED(function_get_value.get_return_type() == query_cvr_type<int const&>());
	KM_TEST_REQUIRED(function_get_value.get_formal_arguments_count() == 0);
	KM_TEST_REQUIRED(function_get_value.get_formal_argument(0).get_name().empty());
	KM_TEST_REQUIRED(!function_get_value.get_formal_argument(0).get_type().is_valid());
	KM_TEST_REQUIRED(function_get_value.get_formal_argument(0).get_default_value().is_empty());

	// Static member.
	function const function_random = type_member_functions.get_function(2);
	KM_TEST_REQUIRED(function_random.is_valid());
	KM_TEST_REQUIRED(function_random.get_name() == "random"_sv);
	KM_TEST_REQUIRED(function_random.is_invocable());
	KM_TEST_REQUIRED(!function_random.is_global());
	KM_TEST_REQUIRED(function_random.is_member());
	KM_TEST_REQUIRED(function_random.is_static_member());
	KM_TEST_REQUIRED(!function_random.is_const());
	KM_TEST_REQUIRED(function_random.get_object_type() == query_type<member_functions>());
	KM_TEST_REQUIRED(function_random.get_object_cv_type() == query_cvr_type<member_functions>());
	KM_TEST_REQUIRED(function_random.get_return_type() == query_cvr_type<float>());
	KM_TEST_REQUIRED(function_random.get_formal_arguments_count() == 1);
	KM_TEST_REQUIRED(function_random.get_formal_argument(0).get_name() == "even"_sv);
	KM_TEST_REQUIRED(function_random.get_formal_argument(0).get_type() == query_cvr_type<bool>());
	KM_TEST_REQUIRED(function_random.get_formal_argument(0).get_default_value().get_cvr_type() == query_cvr_type<bool const&>());
	KM_TEST_REQUIRED(*static_cast<bool const*>(function_random.get_formal_argument(0).get_default_value().get_raw_const_pointer()) == false);
	KM_TEST_REQUIRED(function_random.get_formal_argument(1).get_name().empty());
	KM_TEST_REQUIRED(!function_random.get_formal_argument(1).get_type().is_valid());
	KM_TEST_REQUIRED(function_random.get_formal_argument(1).get_default_value().is_empty());

	// No other functions.
	KM_TEST_REQUIRED(!type_member_functions.get_function(3).is_valid());

	// All the functions must be different.
	KM_TEST_REQUIRED(function_get_value != function_set_value);
	KM_TEST_REQUIRED(function_random != function_set_value);
	KM_TEST_REQUIRED(function_random != function_get_value);
}

// Test that invokable functions can be invoked with the correct parameters.
KM_TEST("km/rtti/function/invoke")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	{
		// Global routine.
		function const function_global_routine = query_function<std::addressof(global_routine)>();
		KM_TEST_REQUIRED(function_global_routine.is_invocable());

		global_routine_invoked = false;
		std::optional<object> const result = function_global_routine.invoke(to_span(make_object_array_by_copy<int, float, char const>(1, 3.14f, 'c')));

		KM_TEST_REQUIRED(result.has_value());
		// Methods with void return type return an empty object on success.
		KM_TEST_REQUIRED(result.value().is_empty());
		// Verify the side effect.
		KM_TEST_REQUIRED(global_routine_invoked);
	}

	{
		// Global function returning by value.
		function const function_global_function_return_by_value = query_function<std::addressof(global_function_return_by_value)>();
		KM_TEST_REQUIRED(function_global_function_return_by_value.is_invocable());

		constexpr int params[] = { 3, 8 };
		std::optional<object> const result = function_global_function_return_by_value.invoke(to_span(copy_array_to_object_array(params)));

		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result.value().get_cvr_type() == query_cvr_type<int>());
		KM_TEST_REQUIRED(*static_cast<int*>(result.value().get_raw_pointer()) == global_function_return_by_value(params[0], params[1]));
	}

	{
		// Global function returning by reference.
		function const function_global_function_return_by_reference = query_function<std::addressof(global_function_return_by_reference)>();
		KM_TEST_REQUIRED(function_global_function_return_by_reference.is_invocable());

		std::optional<object> const result = function_global_function_return_by_reference.invoke({});

		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result.value().get_cvr_type() == query_cvr_type<bool&>());
		KM_TEST_REQUIRED(result.value().get_raw_pointer() == std::addressof(global_function_return_by_reference()));
	}

	// Type with member functions.
	type const type_member_functions = query_type<member_functions>();
	object const this_object = object::make<member_functions>(default_initialization);
	KM_TEST_REQUIRED(!this_object.is_empty());
	member_functions* const this_object_pointer = static_cast<member_functions*>(this_object.get_raw_pointer());
	KM_TEST_REQUIRED(this_object_pointer != nullptr);

	{
		// Non-static non-const member method.
		function const function_set_value = type_member_functions.get_function(0);
		KM_TEST_REQUIRED(function_set_value.is_invocable());

		constexpr int params[] = { 2 };
		this_object_pointer->value = 5;
		std::optional<object> const result = function_set_value.invoke(this_object, to_span(copy_array_to_object_array(params)));

		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result.value().is_empty());
		// Verify the side effect.
		KM_TEST_REQUIRED(this_object_pointer->value == params[0]);
	}

	{
		// Non-static const member function.
		function const function_get_value = type_member_functions.get_function(1);
		KM_TEST_REQUIRED(function_get_value.is_invocable());

		this_object_pointer->value = 77;
		std::optional<object> const result = function_get_value.invoke(this_object, {});

		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result.value().get_cvr_type() == query_cvr_type<int const&>());
		KM_TEST_REQUIRED(result.value().get_raw_const_pointer() == &this_object_pointer->get_value());
	}

	{
		// Static member.
		function const function_random = type_member_functions.get_function(2);
		KM_TEST_REQUIRED(function_random.is_invocable());

		constexpr bool params[] = { true };
		// Static methods can be invoked without an object.
		std::optional<object> const result = function_random.invoke(to_span(copy_array_to_object_array(params)));

		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result.value().get_cvr_type() == query_cvr_type<float>());
		KM_TEST_REQUIRED(*static_cast<float const*>(result.value().get_raw_const_pointer()) == member_functions::random(params[0]));
	}
}

// Test that global and static member functions can be invoked regardless of whether a 'this' object is provided or not.
KM_TEST("km/rtti/function/invoke_static_global_with_this")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	{
		// Global method.
		function const function_global_routine = query_function<std::addressof(global_routine)>();
		KM_TEST_REQUIRED(function_global_routine.is_invocable());

		global_routine_invoked = false;
		// Invoke with a 'this' object as argument.
		std::optional<object> const result = function_global_routine.invoke({}, to_span(make_object_array_by_copy<int, float, char const>(2, 7.15f, 'd')));

		KM_TEST_REQUIRED(result.has_value());
		// Methods with void return type return an empty object on success.
		KM_TEST_REQUIRED(result.value().is_empty());
		// Verify the side effect.
		KM_TEST_REQUIRED(global_routine_invoked);
	}

	{
		// Global function returning by value.
		function const function_global_function_return_by_value = query_function<std::addressof(global_function_return_by_value)>();
		KM_TEST_REQUIRED(function_global_function_return_by_value.is_invocable());

		constexpr int params[] = { 7, 2 };
		// Invoke with a 'this' object as argument.
		std::optional<object> const result = function_global_function_return_by_value.invoke({}, to_span(copy_array_to_object_array(params)));

		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result.value().get_cvr_type() == query_cvr_type<int>());
		KM_TEST_REQUIRED(*static_cast<int*>(result.value().get_raw_pointer()) == global_function_return_by_value(params[0], params[1]));
	}

	{
		// Global function returning by reference.
		function const function_global_function_return_by_reference = query_function<std::addressof(global_function_return_by_reference)>();
		KM_TEST_REQUIRED(function_global_function_return_by_reference.is_invocable());

		// Invoke with a 'this' object as argument.
		std::optional<object> const result = function_global_function_return_by_reference.invoke({}, {});

		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result.value().get_cvr_type() == query_cvr_type<bool&>());
		KM_TEST_REQUIRED(result.value().get_raw_pointer() == std::addressof(global_function_return_by_reference()));
	}

	{
		// Static member.
		function const function_random = query_type<member_functions>().get_function(2);
		KM_TEST_REQUIRED(function_random.is_invocable());

		constexpr bool params[] = { false };
		// Invoke with a 'this' object as argument.
		std::optional<object> const result = function_random.invoke({}, to_span(copy_array_to_object_array(params)));

		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result.value().get_cvr_type() == query_cvr_type<float>());
		KM_TEST_REQUIRED(*static_cast<float*>(result.value().get_raw_pointer()) == member_functions::random(params[0]));
	}
}

// Test that functions invoked with the wrong arguments (wrong number or type, including 'this') return an empty optional.
KM_TEST("km/rtti/function/invoke_wrong_arguments")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	{
		// Less arguments (including default arguments).
		function const function_global_routine = query_function<std::addressof(global_routine)>();
		KM_TEST_REQUIRED(function_global_routine.is_invocable());

		global_routine_invoked = false;
		std::optional<object> const result = function_global_routine.invoke(to_span(make_object_array_by_copy<int, float>(3, 0.f)));
		KM_TEST_REQUIRED(!result.has_value());
	}

	{
		// More arguments.
		function const function_global_function_return_by_reference = query_function<std::addressof(global_function_return_by_reference)>();
		KM_TEST_REQUIRED(function_global_function_return_by_reference.is_invocable());

		std::optional<object> const result = function_global_function_return_by_reference.invoke(to_span(make_object_array_by_copy<signed short>(1000)));
		KM_TEST_REQUIRED(!result.has_value());
	}

	{
		// Arguments with wrong type.
		function const function_global_function_return_by_value = query_function<std::addressof(global_function_return_by_value)>();
		KM_TEST_REQUIRED(function_global_function_return_by_value.is_invocable());

		std::optional<object> const result = function_global_function_return_by_value.invoke(to_span(make_object_array_by_copy<float, int>(4.f, 17)));
		KM_TEST_REQUIRED(!result.has_value());
	}

	{
		// Empty or no 'this' at all for non-static member method.
		function const function_set_value = query_type<member_functions>().get_function(0);
		KM_TEST_REQUIRED(function_set_value.is_invocable());

		constexpr int params[] = { 999 };
		auto const arguments = copy_array_to_object_array(params);

		{
			// Empty 'this'.
			std::optional<object> const result = function_set_value.invoke({}, to_span(arguments));
			KM_TEST_REQUIRED(!result.has_value());
		}

		{
			// No 'this' at all.
			std::optional<object> const result = function_set_value.invoke(to_span(arguments));
			KM_TEST_REQUIRED(!result.has_value());
		}
	}

	{
		// Wrong type of 'this' for non-static member function.
		function const function_get_value = query_type<member_functions>().get_function(1);
		KM_TEST_REQUIRED(function_get_value.is_invocable());

		object const this_object = object::make<int>(default_initialization);
		std::optional<object> const result = function_get_value.invoke(this_object, {});
		KM_TEST_REQUIRED(!result.has_value());
	}
}
// Test that functions can be invoked with less actual arguments than their formal ones if they provide default values for the missing arguments.
KM_TEST("km/rtti/function/invoke_default_arguments")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	{
		function const function_global_function_return_by_value = query_function<std::addressof(global_function_return_by_value)>();
		KM_TEST_REQUIRED(function_global_function_return_by_value.is_invocable());
		// Sanity check to make sure the default value stored in the function's info is correct.
		KM_TEST_REQUIRED(function_global_function_return_by_value.get_formal_argument(1).get_default_value().get_cvr_type() == query_cvr_type<int const&>());
		KM_TEST_REQUIRED(global_function_return_by_value(8) == global_function_return_by_value(8, *static_cast<int const*>(function_global_function_return_by_value.get_formal_argument(1).get_default_value().get_raw_const_pointer())));

		constexpr int params[] = { 17 };
		std::optional<object> const result = function_global_function_return_by_value.invoke(to_span(copy_array_to_object_array(params)));

		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result.value().get_cvr_type() == query_cvr_type<int>());
		KM_TEST_REQUIRED(*static_cast<int*>(result.value().get_raw_pointer()) == global_function_return_by_value(params[0]));
	}

	{
		// Static member.
		function const function_random = query_type<member_functions>().get_function(2);
		KM_TEST_REQUIRED(function_random.is_invocable());
		// Sanity check to make sure the default value stored in the function's info is correct.
		// get_default_value() always returns a const reference.
		KM_TEST_REQUIRED(function_random.get_formal_argument(0).get_default_value().get_cvr_type() == query_cvr_type<bool const&>());
		KM_TEST_REQUIRED(member_functions::random() == member_functions::random(*static_cast<bool const*>(function_random.get_formal_argument(0).get_default_value().get_raw_const_pointer())));

		// Static methods can be invoked without an object.
		std::optional<object> const result = function_random.invoke({});

		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result.value().get_cvr_type() == query_cvr_type<float>());
		KM_TEST_REQUIRED(*static_cast<float*>(result.value().get_raw_pointer()) == member_functions::random());
	}
}

#if KM_RTTI_UNIT_TESTS_WITH_EXTERNAL_LIBRARY

// Verify that RTTI identifiers for the same function are the same, even if they're obtained from different shared libraries.
// This test assumes that km.rtti is compiled as shared library, and that the functions in the external_library namespace are provided by another shared library.
KM_TEST("km/rtti/function/external_library")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	function const to_float_function_from_this_module = query_function<std::addressof(external_library::to_float)>();
	function const to_float_function_from_other_module = external_library::get_to_float_function();
	KM_TEST_REQUIRED(to_float_function_from_this_module == to_float_function_from_other_module);
}

// Verify that a private function defined in an external shared library that is registered with RTTI can be used correctly from a different shared library.
// This test assumes that km.rtti is compiled as shared library, and that the functions in the external_library namespace are provided by another shared library.
KM_TEST("km/rtti/function/external_private_function")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	function const external_private_function = external_library::get_private_function();

	// Check the function's properties.
	KM_TEST_REQUIRED(external_private_function);
	KM_TEST_REQUIRED(external_private_function.is_global());
	KM_TEST_REQUIRED(external_private_function.is_invocable());
	KM_TEST_REQUIRED(!external_private_function.is_member());
	KM_TEST_REQUIRED(!external_private_function.is_static_member());
	KM_TEST_REQUIRED(!external_private_function.is_const());
	KM_TEST_REQUIRED(!external_private_function.get_object_type().is_valid());
	KM_TEST_REQUIRED(!external_private_function.get_object_cv_type().is_valid());
	KM_TEST_REQUIRED(external_private_function.get_return_type() == query_cvr_type<int>());
	KM_TEST_REQUIRED(external_private_function.get_formal_arguments_count() == 1);
	KM_TEST_REQUIRED(external_private_function.get_formal_argument(0).get_name() == "t_value"_sv);
	KM_TEST_REQUIRED(external_private_function.get_formal_argument(0).get_type() == query_cvr_type<float>());
	KM_TEST_REQUIRED(external_private_function.get_formal_argument(0).get_default_value().is_empty());
	KM_TEST_REQUIRED(!external_private_function.get_formal_argument(1).get_type().is_valid());
	KM_TEST_REQUIRED(external_private_function.get_formal_argument(1).get_default_value().is_empty());

	// Invoke the function and check the result.
	float constexpr value = 7.f;
	int constexpr expected_result = 5; // static_cast<int>(std::ceil(value * 2.f / 3.f));
	object const argument = object::make(copy_initialization, value);
	std::optional<object> const result = external_private_function.invoke({ &argument, 1 });
	KM_TEST_REQUIRED(result.has_value());
	KM_TEST_REQUIRED(result->get_cvr_type() == query_cvr_type<int>());
	KM_TEST_REQUIRED(*static_cast<int*>(result->get_raw_pointer()) == expected_result);
}

#endif

}
